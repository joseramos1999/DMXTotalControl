/*
  DMX Total Control
  fxtools.h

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

#ifndef FXTOOLS_H
#define FXTOOLS_H

#include <QObject>
#include <QVariant>
#include <QMap>
#include <QSet>
#include <QUrl>
#include <QJsonObject>
#include <QPointer>
#include <functional>

#include "fxscene.h"

class QTimer;
class Programmer;
class AppSettings;
class Doc;

/** The FX layers as the UI sees them */
namespace FxTools
{
    QVariantMap layerToMap(const FXScene::Layer &layer);
    /** $base with the keys of $map */
    FXScene::Layer layerFromMap(const QVariantMap &map, const FXScene::Layer &base = FXScene::Layer());
    /** A new FX on $param: a circle for pan/tilt, a sine wave for the rest */
    FXScene::Layer defaultLayer(const QString &param);
    /** DMX Total Control: a link group none of $layers has (above $after too) */
    int newLink(const QList<FXScene::Layer> &layers, int after = 0);
    /** What linked layers share: the speed and the timing (DMX Total Control:
     *  the pattern over the plan too: planKeys) */
    QStringList timingKeys();
    /** DMX Total Control: the fields of a pattern over the 2D plan */
    QStringList planKeys();
    /** What a fixture can do its own way in an FX: the shape, the size, the
     *  direction, the phase. The speed and the timing are the FX's, so its
     *  fixtures stay together */
    QStringList ownKeys();
    /** The $fixtures of $layer take the ownKeys() of $changes as their own */
    void setOwn(FXScene::Layer &layer, const QList<quint32> &fixtures, const QVariantMap &changes);
    /** The fixtures of $layer (only $fixtures, when given) do what the layer
     *  does on $keys again */
    void clearOwn(FXScene::Layer &layer, const QStringList &keys, const QList<quint32> &fixtures = {});

    /** What each fixture of an FX has by hand: its shift (degrees behind) and
     *  its delay (ms behind). Not in ownKeys(): changing the shape, the phase
     *  or the timing, or "Like the rest", keeps them */
    QStringList offsetKeys();
    /** The $fixtures of $layer get $value (bounded) as their $key of offsetKeys().
     *  The fixtures are not checked against the layer (one with no fixtures of
     *  its own has all the ones of its scene): the callers do */
    void setOffset(FXScene::Layer &layer, const QList<quint32> &fixtures, const QString &key, int value);
    /** $key spread over $inEffectOrder: 0 on the first to $last on the last */
    void fanOffset(FXScene::Layer &layer, const QList<quint32> &inEffectOrder, const QString &key, int last);
    /** How many fixtures of $layer do the shape, size, direction or phase their own way */
    int ownShapeCount(const FXScene::Layer &layer);
    /** DMX Total Control: all of $shape as what a fixture does its own way
     *  (its shift and delay too), to take it into another FX */
    FXScene::Own shapeAsOwn(const FXScene::Shape &shape);
    /** DMX Total Control: the ownKeys() $shapes don't all share: { key: true } */
    QVariantMap mixedKeys(const QList<FXScene::Shape> &shapes);
    /** DMX Total Control: the timingKeys() $layers don't all share (the BPM
     *  only off the BPM of the show, the size of the sets only with sets) */
    QVariantMap mixedTiming(const QList<FXScene::Layer> &layers);
    /** DMX Total Control: whether the panel says «Mirror»: $layer is a mirror
     *  (FXScene::mirrorTwins over $order) and none of its twins goes the
     *  other way only by going backwards on a figure whose reverse is not
     *  its mirror in pan (an eight, a diagonal, a circle turned 90°...:
     *  «Invert pan» is) */
    bool showsMirror(const FXScene::Layer &layer, const QList<quint32> &order);
    /** How many fixtures of $layer have a shift or a delay */
    int offsetCount(const FXScene::Layer &layer);
    /** The fixtures of $layer (or $sceneFixtures when it has none of its own)
     *  in the order of the effect: [{ id, name, selected, place (degrees
     *  behind in the wave, -1: none), step (1..., 0: none), shift, delay,
     *  virtual (a dimmer FX dims its colour: it has no dimmer), group (with
     *  «By group», the name of the group of its set; "": alone) }] */
    QVariantList fixtureRows(const Doc *doc, const FXScene::Layer &layer, const QList<quint32> &sceneFixtures,
                             const QList<quint32> &selected);
    /** DMX Total Control: the virtual dimmer of $layer on $fixtures (its own
     *  ones, or these when it has none): { virtualCount (the fixtures without
     *  a dimmer a dimmer FX dims), virtualBase (-1: auto), virtualLevel (the
     *  level it dims from, 0-255, auto from the bases in $values). The other
     *  FX dim none: their level is their base, or 255 */
    QVariantMap virtualDimmer(const Doc *doc, const FXScene::Layer &layer, const QList<quint32> &fixtures,
                              const QHash<QPair<quint32, quint32>, uchar> &values);

    /** DMX Total Control: what one fixture of an FX did, for a macro saved
     *  fixture by fixture: its base values by parameter (0-255) and what it
     *  did its own way (its shift and delay included) */
    struct FixtureLook
    {
        QMap<QString, int> bases;
        FXScene::Own own;

        bool operator==(const FixtureLook &other) const { return bases == other.bases && own == other.own; }
    };
    /** The values $own has (ownKeys() and offsetKeys()), and back, bounded */
    QVariantMap ownToMap(const FXScene::Own &own);
    FXScene::Own ownFromMap(const QVariantMap &map);
    /** Whether the bases of $param spread between two places (a fan); not
     *  the wheels and the shutter, whose values are slots */
    bool interpolates(const QString &param);
    /** The place (0..m-1) of $m looks the fixture $i of $n takes: the first
     *  the first, the last the last, the ones in between spread */
    int nearestPlace(int i, int n, int m);
    /** What each one of $n fixtures takes from $looks (none: none): the shape
     *  and the slots from its nearest place, the other bases, the shift and the delay in
     *  between the two places around it. DMX Total Control: what repeats
     *  every 2 or 3 places (twice at least: every other one backwards, two
     *  colours) repeats so on any count; halves, fans and delays stretch */
    QList<FixtureLook> looksFor(const QList<FixtureLook> &looks, int n);

    /** $samples values (-1..1) of a mode, to draw it */
    QVariantList modeCurve(int mode, int samples);
    /** $samples points {x, y} (-1..1) of a figure, to draw it */
    QVariantList figurePath(int figure, int samples);

    /** DMX Total Control: what each fixture of $layer does, in its order: the
     *  values $valueOf gives (-1: none) to its channels of the parameter (pan
     *  and tilt for pan/tilt; none for a virtual dimmer, whose level is the
     *  layer's) and its own way */
    QList<FixtureLook> fixtureLooks(const Doc *doc, const FXScene::Layer &layer,
                                    const std::function<int(quint32, quint32)> &valueOf);
    /** DMX Total Control: $layers with one by parameter, for a macro: the
     *  fixtures of another one of a parameter join the first one, each in its
     *  place by number and doing what it did as its own. $otherTiming: whether
     *  one of them went at another speed or timing (the first one's stays) */
    QList<FXScene::Layer> layersByParam(const Doc *doc, const QList<FXScene::Layer> &layers,
                                        bool *otherTiming = nullptr);
    /** DMX Total Control: a preview without fixtures: $layer on a row of
     *  $count, each one its own way from the place it takes in $looks
     *  (lookAt), at $cyclePos cycles going at $bpm (x1), read as
     *  FXScene::previewLayer reads a stopped scene. By place in the row:
     *  [{ fixture (its place), value (-1..1) }], or for pan/tilt
     *  [{ fixture, x, y }] (-1..1 is its widest swing) */
    QVariantList sampleLayer(const FXScene::Layer &layer, const QList<FixtureLook> &looks, int count,
                             qreal cyclePos, qreal bpm);
    /** DMX Total Control: $text as a search compares it: no case, no accents */
    QString searchFold(const QString &text);

    /** Old effects as FX: a Move FX or a Curve FX. Nullptr for anything else.
     *  DMX Total Control: without the fixtures $excluded (the protected
     *  special effects: as values of an FX scene they could fire); $leftOut:
     *  how many of them it had. Nullptr too when it had only those */
    FXScene *convert(Doc *doc, const Function *function, const QSet<quint32> &excluded = QSet<quint32>(),
                     int *leftOut = nullptr);
}

/**
 * The FX macros: ready made effects that go on the selected fixtures
 * of the programmer, the factory ones and the ones the user saves. The
 * user's are global: a file in the user folder, for every show.
 */
class FxMacros : public QObject
{
    Q_OBJECT

    /** [{ id, name, category, factory, panTilt, figure, rotate, mode, params,
     *  perFixture (saved fixture by fixture), fixtureCount (how many).
     *  DMX Total Control (FX ola B): favourite, anyParam (a shape for the
     *  parameter chosen when it goes on: categories "any" and "plan"),
     *  onPlan (a pattern over the 2D plan: its preview has the fixtures
     *  where they hang), search (the name as a search compares it:
     *  searchKey) }]: the factory ones, then the user's ("user") */
    Q_PROPERTY(QVariantList macros READ macros NOTIFY macrosChanged)
    /** DMX Total Control (FX ola B): «Este show»: the FX scenes of the show
     *  as macros, the same keys as macros() (category "show", id
     *  "show:<function ID>"), by name. Read only: no favourite, no rename,
     *  no update; nothing of them is saved anywhere */
    Q_PROPERTY(QVariantList showMacros READ showMacros NOTIFY showMacrosChanged)
    /** DMX Total Control (FX ola B): the ids of the favourite macros (of
     *  this computer: AppSettings) that are here, in their order */
    Q_PROPERTY(QStringList favourites READ favourites NOTIFY macrosChanged)

public:
    FxMacros(Programmer *programmer, QObject *parent = nullptr);

    /** DMX Total Control: the favourites are kept in $settings (none: for
     *  this run only) */
    void setSettings(AppSettings *settings);

    QVariantList macros() const;
    QVariantList showMacros() const;
    QStringList favourites() const;

    /** Put a macro on the selection of the programmer. @return false if none of
     *  its parameters is there. DMX Total Control (FX ola B): $options
     *  "param": the parameter a macro for any parameter goes on (else the
     *  last one touched; never pan/tilt), "onTop": add it on top of the FX
     *  there are (Programmer::applyFxMacro); an id of «Este show» too */
    Q_INVOKABLE bool apply(const QString &id, const QVariantMap &options = QVariantMap());
    /** DMX Total Control: why the macro $id can't go on $param (a macro for
     *  any parameter without one, or on pan/tilt), or "" */
    Q_INVOKABLE QString applyBlocked(const QString &id, const QString &param) const;

    /** DMX Total Control (FX ola E): «Macro FX en un grupo». Until closeAside,
     *  the macros see and go on the fixtures of group $groupId (-1: all of
     *  them) in a programmer apart (Programmer::aside): the preview, apply and
     *  applyBlocked too. @return its FX parameters (Programmer::fxParams) */
    Q_INVOKABLE QVariantList openAside(int groupId);
    Q_INVOKABLE void closeAside();
    /** The macro $id on the fixtures of openAside (one for any parameter: on
     *  $param), recorded as a scene $name. @return its ID; -1 when none of
     *  them has what it moves */
    Q_INVOKABLE int createScene(const QString &id, const QString &param, const QString &name);

    /** The FX of the programmer as a new macro: one layer by parameter, with
     *  what each of its fixtures did by its place in the FX (none when they
     *  all did the same). @return its id, or "" */
    Q_INVOKABLE QString save(const QString &name);
    /** DMX Total Control: what the last save has to say (FX of a parameter
     *  that went in as one at the speed of the first), or "" */
    Q_INVOKABLE QString saveNote() const;
    Q_INVOKABLE void rename(const QString &id, const QString &name);
    /** (DMX Total Control: and out of the favourites) */
    Q_INVOKABLE void remove(const QString &id);

    /** DMX Total Control (FX ola B): a macro in the favourites or out (not one
     *  of «Este show»). @return false for an id that is not one */
    Q_INVOKABLE bool setFavourite(const QString &id, bool favourite);
    /** «Duplicar en Mías»: a copy of any macro among the user's, «… (copy)»;
     *  a macro for any parameter on $param (as apply). A copy of a factory
     *  one keeps its rules. @return its id, or "" */
    Q_INVOKABLE QString duplicate(const QString &id, const QString &param = QString());
    /** «Actualizar con el programador»: a macro of the user takes the FX of
     *  the programmer as save() makes them, with its id and its name.
     *  @return false when it is no macro of the user or there are no FX */
    Q_INVOKABLE bool update(const QString &id);
    /** «Cambiar la forma»: the FX of the selection on the parameters of the
     *  macro take its shape and keep their timing (Programmer::swapFxShape).
     *  @return whether one did */
    Q_INVOKABLE bool swapShape(const QString &id, const QString &param = QString());
    /** Why swapShape can't, or "" */
    Q_INVOKABLE QString swapBlocked(const QString &id, const QString &param = QString()) const;

    /** DMX Total Control: the hover preview: macro $id $ms after it started
     *  on a row of PreviewCount fixtures (each layer at its BPM, or the BPM
     *  of the show, times its multiplier), as the engine plays it:
     *  { kind: "level" (a brightness), "colour" (from its red, green and
     *  blue, else its cyan, magenta and yellow) or "position" (pan/tilt),
     *  dots: [{ level 0..1, colour "#rrggbb" ("" but a colour), x, y
     *  (-1..1, by the widest swing) }], layers: [{ param, cycle,
     *  values (FxTools::sampleLayer) }] }; {} for no macro.
     *  One over the 2D plan (onPlan): on the selected fixtures it would go
     *  on, from the values they have (one for any parameter: on $param, as
     *  apply), PlanDots of them at most; with none, on a stage of 8 x 4.
     *  Its x and y are mm from the first one of the left and of the back;
     *  width and depth, what they take; no layers */
    Q_INVOKABLE QVariantMap sample(const QString &id, qreal ms, const QString &param = QString()) const;
    static const int PreviewCount = 8;
    static const int PlanDots = 100;

    /** DMX Total Control (FX ola B): the library. A .dtcfxlib file
     *  { format "dtc-fx-library", version 1, macros: [the objects of the
     *  macros file] } with the macros of the user $ids (all of them: none
     *  given). Says how it went (message) */
    Q_INVOKABLE bool exportMacros(const QStringList &ids, const QUrl &url);
    /** The most macros of the user («Mías»: a save, a copy or an import
     *  that would pass it, none) and so of a library (one with more: none
     *  of them) */
    static constexpr int LibraryLimit = 1000;
    /** What importing $url would do, nothing changed: { ok, error, count,
     *  added (new ones, a factory id as a copy), same (already there, they
     *  go silently), conflicts: [{ id, name, existing (its name here) }] };
     *  not ok either when the new ones take «Mías» past LibraryLimit */
    Q_INVOKABLE QVariantMap checkImport(const QUrl &url) const;
    /** Import $url: a new macro is added, the same one is left, one with
     *  the id of another of the user does what $choices says by its id:
     *  "replace", "both" (the imported one with a new id and « (2)») or
     *  "skip" (the default). A factory id is never replaced: a copy. A bad
     *  file changes nothing, nor one that would take «Mías» past
     *  LibraryLimit. { ok, error, added, replaced, skipped, same,
     *  text } (and message) */
    Q_INVOKABLE QVariantMap importMacros(const QUrl &url, const QVariantMap &choices = QVariantMap());

    /** $text as the search compares it (FxTools::searchFold) */
    Q_INVOKABLE QString searchKey(const QString &text) const;

    /** DMX Total Control: what a macro puts on, { id, category, layers
     *  (FxTools::layerToMap without "fixtures"), bases { param: 0-255 },
     *  looks (by layer: [{ bases, own }]) }; {} for none (tests pin the
     *  factory ones with it) */
    QVariantMap recipe(const QString &id) const;

    /** Where the user's macros are (tests use another file) */
    QString filePath() const;
    void setFilePath(const QString &path);

signals:
    void macrosChanged();
    void showMacrosChanged();
    /** DMX Total Control: how an export or an import went (FX ola B: and a
     *  macros file that could not be written: nothing changed) */
    void message(const QString &text, bool isError);

private slots:
    /** DMX Total Control: FX scenes came, went or changed: «Este show» is
     *  checked once things settle */
    void slotFunctionsChanged();
    void slotFunctionChanged(quint32 id);
    void slotCheckShow();

private:
    struct Macro
    {
        QString id;
        QString name;
        QString category;
        bool factory = false;
        QList<FXScene::Layer> layers;
        /** base values by parameter, 0-255 */
        QMap<QString, int> bases;
        /** DMX Total Control: by layer, what each fixture of its FX did, in
         *  their order. Empty: the same for all (for any selection) */
        QList<QList<FxTools::FixtureLook>> looks;
        /** DMX Total Control (FX ola B): a copy of a factory one goes on by
         *  the rules of the factory ones of this category (saved as
         *  "rules"); "" for the rest */
        QString rules;
    };
    /** A library read from a file (readLibrary) */
    struct Library
    {
        QList<Macro> macros;
        QString error;
    };

    void buildFactory();
    void load();
    bool write() const;
    /** DMX Total Control (FX ola B): write the user's macros; a file that
     *  can't be written: they go back to $before and a message says so */
    bool commit(const QList<Macro> &before);
    /** DMX Total Control (FX ola B): «Mías» holds LibraryLimit already (a
     *  message says so): no other one goes in */
    bool mineFull();
    const Macro *find(const QString &id) const;
    /** DMX Total Control: any macro: of the factory, of the user, or of
     *  «Este show» (made from its FX scene) */
    bool resolve(const QString &id, Macro *macro) const;
    bool showMacro(quint32 functionId, Macro *macro) const;
    QVariantMap entryOf(const Macro &m) const;
    /** The FX of the programmer into $m, as save() takes them */
    bool fromProgrammer(Macro &m);
    /** A layer on "*": a macro for any parameter */
    static bool anyParam(const Macro &m);
    /** Its "*" on $param (else the last one touched); false when it can't.
     *  DMX Total Control: with a pattern over the plan, the dimmer from dark
     *  to full, another one from the value it has: down when most of the
     *  fixtures have it above half */
    bool resolveAny(Macro &m, const QString &param) const;
    /** DMX Total Control: a pattern over the 2D plan, but on pan/tilt (whose
     *  preview is the movement) */
    static bool onPlan(const Macro &m);
    /** DMX Total Control: the selected fixtures an FX on one of $params goes
     *  on, in their order, and the value each one has of them (and of the
     *  rest of a colour). Kept until the selection or a value changes: the
     *  previews ask for it many times a second */
    struct Stage
    {
        QList<quint32> fixtures;
        QHash<QString, QList<int>> bases;
    };
    Stage stageOf(const QStringList &params) const;
    static QJsonObject macroToJson(const Macro &m);
    /** $obj as a macro. $strict (an import): anything wrong in it, false */
    static bool macroFromJson(const QJsonObject &obj, Macro *m, bool strict);
    Library readLibrary(const QUrl &url) const;
    /** What an imported macro is to the user's $user: a new one, a copy (an
     *  id of the factory or of «Este show»: never replaced), the same one,
     *  or another one with the id of one of them */
    enum class Fate { New, Copy, Same, Conflict };
    Fate fateOf(const QList<Macro> &user, const Macro &m) const;
    int userIndex(const QString &id) const;
    /** An id the user's macros can't have: a factory one, «Este show» */
    bool reservedId(const QString &id) const;
    /** $name, else with « (2)», « (3)»... none of $among has; $numbered: with
     *  one in any case */
    static QString uniqueName(const QList<Macro> &among, const QString &name, bool numbered = false);
    /** $layer (its fixtures doing $looks) into $m, as save() keeps it: no
     *  fixtures; the looks only when they don't all do the same */
    static void takeLayer(Macro &m, FXScene::Layer layer, QList<FxTools::FixtureLook> looks);
    void writeFavourites();

    Programmer *m_programmer;
    /** (openAside) The programmer apart, while there is one */
    QPointer<Programmer> m_aside;
    /** The one the macros go on: m_aside, else m_programmer */
    Programmer *target() const;
    Doc *m_doc = nullptr;
    QList<Macro> m_factory;
    QList<Macro> m_user;
    QString m_path;
    QString m_saveNote;
    AppSettings *m_settings = nullptr;
    QStringList m_favourites;
    QTimer *m_showTimer = nullptr;
    QVariantList m_shown;
    mutable QHash<QStringList, Stage> m_stages;
};

#endif
