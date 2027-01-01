/*
  DMX Total Control
  programmer.h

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

#ifndef PROGRAMMER_H
#define PROGRAMMER_H

#include <QObject>
#include <QColor>
#include <QList>
#include <QMap>
#include <QPair>
#include <QVariant>

#include <functional>
#include <QSet>
#include <QHash>
#include <QPointF>
#include <QScopedValueRollback>
#include <QTimer>
#include <QElapsedTimer>
#include <QVector>

#include "fxscene.h"
#include "fxtools.h"

class GenericDMXSource;
class QVector3D;
class SceneValue;
class QLCChannel;
class Cuelist;
class Fixture;
class ZoneManager;
class PaletteManager;
class PatchManager;
class Doc;

/**
 * The programmer, the way lighting consoles have it:
 * select fixtures, set their attributes live, then record the result as a
 * scene. Programmer values have priority over running playbacks.
 *
 * Channels of the selected fixtures are merged by what they do (their
 * attribute), so moving the "Pan" fader moves the pan of every selected
 * fixture that has one, whatever the name of its channel.
 */
class Programmer : public QObject
{
    Q_OBJECT
    friend class FixtureClone;

    Q_PROPERTY(QVariantList selection READ selection NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList channels READ channels NOTIFY channelsChanged)
    Q_PROPERTY(bool hasValues READ hasValues NOTIFY valuesChanged)
    Q_PROPERTY(int valuesCount READ valuesCount NOTIFY valuesChanged)
    /** Blind: edit the programmer without sending it to the output */
    Q_PROPERTY(bool blind READ blind WRITE setBlind NOTIFY blindChanged)
    /** The time (ms) of the jumps: a palette, a swatch, @ 50, Beam on, Centre,
     *  Follow and the resets. 0, at once. What is moved by hand (a fader, the
     *  grid) always goes at once. It isn't saved */
    Q_PROPERTY(int fade READ fade WRITE setFade NOTIFY fadeChanged)
    /** What undo() and redo() do: { canUndo, canRedo, undo, redo } (the texts) */
    Q_PROPERTY(QVariantMap history READ history NOTIFY historyChanged)
    /** Pan and tilt of the selection, 0..1: { x, y, available } */
    Q_PROPERTY(QVariantMap position READ position NOTIFY channelsChanged)
    /** The colour the programmer gives the selection: { available, hue (-1:
     *  white or grey, it has none), saturation }, 0..1 */
    Q_PROPERTY(QVariantMap colour READ colour NOTIFY channelsChanged)
    /** The fan of the position of the selection: { pan, tilt (-1..1), mode } */
    Q_PROPERTY(QVariantMap positionFan READ positionFan NOTIFY channelsChanged)
    /** DMX Total Control: «Fijar»: the fixtures whose pan and tilt the scene
     *  it records holds still under the movements (Function::heldFixtures) */
    Q_PROPERTY(QVariantList heldFixtures READ heldFixtures NOTIFY valuesChanged)
    Q_PROPERTY(QVariantMap aim READ aim NOTIFY aimChanged)
    Q_PROPERTY(QVariantList fxLayers READ fxLayers NOTIFY fxChanged)
    Q_PROPERTY(QVariantList fxParams READ fxParams NOTIFY fxParamsChanged)
    Q_PROPERTY(QString lastParam READ lastParam WRITE setLastParam NOTIFY lastParamChanged)
    /** Highlight: the selection at full in open white, over everything, not recorded */
    Q_PROPERTY(bool highlight READ highlight WRITE setHighlight NOTIFY highlightChanged)
    /** Going through the selection one fixture at a time: { active, index, count } */
    Q_PROPERTY(QVariantMap stepping READ stepping NOTIFY selectionChanged)
    /** The fixtures it goes through, for their marks on the plan (none: the
     *  whole show, nothing to tell apart) */
    Q_PROPERTY(QVariantList stepFixtures READ stepFixtures NOTIFY selectionChanged)
    /** How many selections selectionBack() and selectionForward() have:
     *  { back, forward } */
    Q_PROPERTY(QVariantMap selectionTrail READ selectionTrail NOTIFY selectionChanged)
    /** DMX Total Control: how many programmer values are on protected special
     *  effects (CO2, flames...): kept to be recorded, never sent */
    Q_PROPERTY(int heldEffects READ heldEffects NOTIFY valuesChanged)
    /** DMX Total Control: the fixture groups isolated on the plan of
     *  «Programar» (their ids, in the order they were isolated): the other
     *  fixtures are locked there. Never saved */
    Q_PROPERTY(QVariantList isolatedGroups READ isolatedGroups NOTIFY isolationChanged)
    /** Their fixtures: each group in its order, without repeats */
    Q_PROPERTY(QVariantList isolatedFixtures READ isolatedFixtures NOTIFY isolationChanged)
    /** DMX Total Control: «Sumar» and «Quitar» of the fixtures of
     *  «Programar» (for a touch screen): "" (a click picks only that
     *  fixture), "add" (a click adds it or takes it out, a rubber band adds)
     *  or "remove". For the session only: off again with each show */
    Q_PROPERTY(QString pickMode READ pickMode WRITE setPickMode NOTIFY pickModeChanged)

public:
    Programmer(Doc *doc, ZoneManager *zones, QObject *parent = nullptr);
    ~Programmer();

    /*********************************************************************
     * Selection
     *********************************************************************/
    QVariantList selection() const;

    Q_INVOKABLE bool isSelected(quint32 fixtureId) const;
    Q_INVOKABLE void select(quint32 fixtureId, bool additive = false);
    Q_INVOKABLE void toggle(quint32 fixtureId);
    Q_INVOKABLE void selectFixtures(const QVariantList &fixtureIds, bool additive = false);
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();

    /** Selection tools. Order follows the 2D plan, left to right (with
     *  groups isolated, among their fixtures only) */
    Q_INVOKABLE void invertSelection();
    /** Keep one fixture every n (1/2, 1/3, 1/4...) */
    Q_INVOKABLE void selectEvery(int n);
    /** Move the selection to the next (1) or previous (-1) fixtures */
    Q_INVOKABLE void shiftSelection(int direction);
    /** DMX Total Control: $fixtureIds out of the selection (one change) */
    Q_INVOKABLE void deselect(const QVariantList &fixtureIds);
    /** DMX Total Control: «Orden»: the same fixtures in another order:
     *  "reverse", by the plan "backFront" (rows from the back, each left to
     *  right: the reading order), "frontBack", "leftRight" (columns from the
     *  left, each from the back), "rightLeft", "outsideIn" (from both ends
     *  to the middle), "insideOut", or "number" (by their numbers). Nothing
     *  selected: nothing done */
    Q_INVOKABLE void orderSelection(const QString &how);
    /** DMX Total Control: «Patrones»: part of the selection (nothing
     *  selected: of the fixtures the tools work on, in the reading order of
     *  the plan): "odd" (the 1st, the 3rd...), "even" (the 2nd, the 4th...),
     *  "firstHalf" or "secondHalf" (the middle one in the first half) */
    Q_INVOKABLE void selectPattern(const QString &pattern);
    /** The selection there was before, and forward again: the last 20 of the
     *  session. Neither the steps of NEXT / PREV nor each fixture added by a
     *  click are one of their own */
    Q_INVOKABLE void selectionBack();
    Q_INVOKABLE void selectionForward();
    QVariantMap selectionTrail() const;
    QString pickMode() const;
    void setPickMode(const QString &mode);

    /*********************************************************************
     * DMX Total Control: groups isolated on the plan of «Programar». While
     * some are, «All», «Invert», ½ ⅓ ¼, ◀ ▶ and NEXT/PREV from nothing
     * selected work on their fixtures only; without, as always. A fixture
     * selected from outside them (the command line, a palette, a cue...)
     * ends the isolation: it never hides a fixture of the selection. It
     * ends with the show, and loses a group that is deleted or emptied
     *********************************************************************/
    QVariantList isolatedGroups() const;
    QVariantList isolatedFixtures() const;
    /** $groupId alone on the plan, all its fixtures selected in its order.
     *  With $add and groups isolated: it joins them (if it isn't one of
     *  them) and its fixtures are added to the selection; with $add and none
     *  isolated, its fixtures are only added. Without $add, $select (some of
     *  its fixtures) is selected instead, in that order, in one step (a
     *  selection of the group; none of them in it: nothing done). A group
     *  without fixtures does nothing */
    Q_INVOKABLE void isolateGroup(quint32 groupId, bool add = false,
                                  const QVariantList &select = QVariantList());
    /** Every fixture can be picked again; the selection stays */
    Q_INVOKABLE void endIsolation();

    /*********************************************************************
     * Values
     *********************************************************************/
    /** The merged channels of the selection:
     *  [{ key, name, group, colour, value, active, capabilities }]. DMX Total
     *  Control: a selection with other fixtures leaves its protected special
     *  effects out; one of only them gives each channel held: true (what it
     *  is given is recorded, never sent) */
    QVariantList channels() const;

    bool hasValues() const;
    int valuesCount() const;
    int heldEffects() const;

    Q_INVOKABLE void setChannelValue(const QString &key, int value);
    Q_INVOKABLE void releaseChannel(const QString &key);
    /** The attribute of a channel of a fixture: the key of its fader ("red", "pan", "gobo"...) */
    QString attributeKey(quint32 fixtureId, quint32 channel) const;
    /** Release the values of $fixtures whose channel matches $match (an effect that is
     *  tried needs them: the programmer would override it). @return how many */
    int releaseChannels(const QList<quint32> &fixtures, const std::function<bool(const QLCChannel *)> &match);
    /** Set every intensity channel without a colour (dimmers) of the selection.
     *  @return how many fixtures have one (RGB-only fixtures don't) */
    Q_INVOKABLE int setDimmer(int value, bool inTime = false);
    /** Mix $color using the RGB/CMY/W channels of the selection */
    Q_INVOKABLE void setColor(const QColor &color, bool inTime = false);
    /** Release every programmer value; $inTime (these three): in the time of
     *  the jumps, not at once */
    Q_INVOKABLE void clear(bool inTime = false);
    /** Release the values of the selected fixtures only */
    Q_INVOKABLE void resetSelected();
    int fade() const;
    void setFade(int ms);

    QVariantMap history() const;
    /** The values and the FX as they were before the last change (one that
     *  goes on, a fader that moves, is a single one). The selection stays.
     *  @return what it undid, or an empty text */
    Q_INVOKABLE QString undo();
    Q_INVOKABLE QString redo();
    /** Nothing to undo from here: a look was loaded to edit (its cue would be
     *  updated with another one), or the patch or a palette changed */
    void forgetHistory();
    /** What the programmer holds now is a step of the history, if it changed
     *  (said by itself when it rests) */
    void settle();
    /** While what it returns lives, what is set or released takes $ms */
    QScopedValueRollback<uint> jump(int ms);

    /** Pan and tilt of the selection from an XY grid, 0..1, with the fine
     *  channels (only those: not a rotation or a speed of pan and tilt). With
     *  a fan, the fixtures go there and keep their fan around it */
    Q_INVOKABLE void setPosition(qreal x, qreal y);
    /** { available, x, y, points: [{ x, y }] the position of each fixture
     *  of the selection with pan or tilt }; with a fan, x and y are its centre.
     *  DMX Total Control: canHold (some has a value of its pan or tilt), held
     *  (all of those are held), someHeld, loose (some pan or tilt of the
     *  selection has no value: nothing holds it) */
    QVariantMap position() const;
    QVariantList heldFixtures() const;
    /** DMX Total Control: «Fijar»: the fixtures of the selection with a value
     *  of their pan or tilt are held, or not. Released, they are no more */
    Q_INVOKABLE void setPositionHeld(bool held);
    /** DMX Total Control: the ones held with a pan or a tilt among $keys */
    QSet<quint32> heldAmong(const QList<QPair<quint32, quint32>> &keys) const;
    QVariantMap colour() const;

    /**
     * A fan of the position: each fixture of the selection (in its order)
     * moves from where it was by up to half the travel times  and 
     * (-1..1): "spread" from one end to the other (-1 to 1), "v" the ends
     * out and the middle still (1 0 1), "first" from the first one (0 to
     * 1). 0 and 0: back where they were. Moved by something else (a
     * palette, released, another selection) the fan starts again from there
     */
    Q_INVOKABLE void setPositionFan(qreal pan, qreal tilt, const QString &mode);
    QVariantMap positionFan() const;

    /** A channel of the position: pan or tilt, coarse or fine (a preset of
     *  them, or one of their groups that isn't a rotation, a speed...) */
    static bool isPositionChannel(const QLCChannel *ch, bool *pan = nullptr, bool *fine = nullptr);

    /** The same on other fixtures than the selection (the SHOW colour wheel and XY grid) */
    void setColorFor(const QList<quint32> &fixtures, const QColor &color);
    void setPositionFor(const QList<quint32> &fixtures, qreal x, qreal y);
    QVariantMap positionFor(const QList<quint32> &fixtures) const;
    /** The colour the programmer gives the first of $fixtures that has one (invalid: none) */
    QColor colorFor(const QList<quint32> &fixtures) const;

    /** Live edits beat the scenes of this priority (0-10) and below */
    void setLivePriority(int priority);
    /** When a scene starts (or a cuelist goes to a cue): "keep" the edits,
     *  release the "channels" it uses (a cue: the ones it changes), or "all" */
    void setReleaseMode(const QString &mode);
    /** Release the edits on the channels a function plays (a cuelist: the
     *  ones its GOs changed since the last time) */
    void releaseUsedBy(quint32 functionId);
    /** Release the edits on these channels. @return true if any was released */
    bool releaseKeys(const QSet<QPair<quint32, quint32>> &keys);

    /** Open the beam: dimmer full and shutter open (white for fixtures without dimmer) */
    Q_INVOKABLE void beamOn();
    /** Close the beam: dimmer at zero and shutter closed */
    Q_INVOKABLE void beamOff();
    /** Pan and tilt to the centre */
    Q_INVOKABLE void centreBeam();

    /*********************************************************************
     * Follow: the moving heads of the selection aim at a point of the plan
     *********************************************************************/
    /** The patch: where the fixtures are and how they hang */
    void setPatch(PatchManager *patch);
    /** DMX Total Control: a programmer apart, blind and empty (a child of this
     *  one): what is done there changes nothing here nor on stage. What it has
     *  to say, this one says */
    Programmer *aside();
    /** The moving heads of the selection aim at the point $x, $y of the
     *  stage plan (mm) at height $z (mm over the floor): their pan and tilt,
     *  with the inversions, limits and swap of the patch undone. Dragged,
     *  each one goes the short way from where it aimed. @return aim() */
    Q_INVOKABLE QVariantMap aimAt(qreal x, qreal y, qreal z);
    /** { active, x, y, z (mm), aimed: [ids], unreachable: [ids out of their
     *  reach], guessed: [ids whose travel is a guess], skipped: [ids of
     *  scanners] }; active until the position is set another way, the
     *  selection changes or the programmer is cleared */
    QVariantMap aim() const;
    /** The $point (mm) Follow aims $fixture at and its $angles (degrees):
     *  false when it doesn't, or its pan and tilt are others since */
    bool aimOf(quint32 fixture, QVector3D *point, QPointF *angles) const;
    /** What the pan and tilt channels of $fixture take to be at $pan and $tilt
     *  (0-1 of their travel) at the output (none: it has no pan nor tilt) */
    static QMap<quint32, uchar> aimValues(Fixture *fixture, qreal pan, qreal tilt);

    /**
     * Spread a channel over the selection, in selection order: from $base
     * to $base + $spread from the first to the last fixture, or from the
     * centre outwards when $fromCentre. A fixture without the channel
     * but with it on each head ("dimmer 1", "dimmer 2"...) sets them all.
     * @return how many fixtures it set
     */
    Q_INVOKABLE int setChannelFan(const QString &key, int base, int spread, bool fromCentre);

    /**
     * The fan of a channel that is not a wheel nor a shutter (channels(): its
     * "fan" and its "fanMode"): each fixture of the selection, in its order,
     * goes from what it had by $amount (-1..1) times the whole travel, shared
     * out as the fan of the position: "spread", "v" or "first". setChannelValue()
     * moves its centre; 0: what they had. Changed by something else, it
     * starts again from there
     */
    Q_INVOKABLE void setFan(const QString &key, qreal amount, const QString &mode);
    /** Colours over the selection, in its order: from $from on the first to
     *  $to on the last one, or $rainbow, every hue once from the one of $from */
    Q_INVOKABLE void spreadColor(const QColor &from, const QColor &to, bool rainbow);

    bool blind() const;
    void setBlind(bool blind);
    /** What it would send alone, blind (its FX moving), the rest of each
     *  fixture at rest: each universe, before the pan/tilt swaps. $ms since the
     *  last time (-1: the real time) */
    QVector<QByteArray> previewFrames(int ms = -1);
    /** The same as the plan shows it (PatchManager::liveStates) */
    Q_INVOKABLE QVariantList previewStates();

    /*********************************************************************
     * Record
     *********************************************************************/
    /** The part of a look $channel is: "intensity", "colour", "position" or
     *  "beam" (the attribute times of the cues; what is none of them goes
     *  with the beam). The FX are a part of their own, "fx" */
    static QString partOf(const QLCChannel *channel);
    /** The parts the programmer holds something of */
    Q_INVOKABLE QStringList heldParts() const;
    /** What it holds of $parts (none given: everything) */
    QMap<QPair<quint32, quint32>, uchar> valuesIn(const QStringList &parts) const;
    QList<FXScene::Layer> fxIn(const QStringList &parts) const;
    /** Store the programmer in a new scene, optionally adding it to a zone.
     *  Only $parts of it, when given. @return the new scene ID, or -1 on error */
    Q_INVOKABLE int recordScene(const QString &name, int zoneIndex = -1, int priority = -1,
                                const QStringList &parts = QStringList());
    /** Overwrite the values of an existing scene with the programmer (with
     *  FX a static scene becomes an FX scene with its ID, except the scene
     *  steps play their channels through: false). With $parts, only what the
     *  programmer holds of them goes in, over the scene: the rest of it stays
     *  (the FX, as a whole) */
    Q_INVOKABLE bool updateScene(quint32 sceneId, const QStringList &parts = QStringList());
    /** The look of a scene (static or with FX), to edit it or to change part of it */
    bool readScene(quint32 sceneId, QMap<QPair<quint32, quint32>, uchar> &values, QList<quint32> &fixtures,
                   QList<FXScene::Layer> &layers, QHash<QPair<quint32, quint32>, int> &refs) const;
    /** That look into the scene: an FX scene with $withFx, else a static one,
     *  whatever it was (it keeps its ID and its settings) */
    bool writeScene(quint32 sceneId, bool withFx, const QMap<QPair<quint32, quint32>, uchar> &values,
                    const QList<quint32> &fixtures, const QList<FXScene::Layer> &layers,
                    const QHash<QPair<quint32, quint32>, int> &refs, const QSet<quint32> &held);
    /** Snapshot: the live edits into an existing scene, over its values on the same channels */
    Q_INVOKABLE bool mergeIntoScene(quint32 sceneId);
    /** Snapshot: everything that leaves the software, on every fixture with light or values,
     *  as a new scene. Not while highlight is on (it isn't part of the look): -1 */
    Q_INVOKABLE int snapshotAll(const QString &name, int zoneIndex = -1, int priority = -1);
    /** Load the values of a scene into the programmer for editing */
    Q_INVOKABLE bool loadScene(quint32 sceneId);

    /** The programmer values, as scene values */
    QList<SceneValue> sceneValues() const;
    /** Replace the programmer with values, selecting their fixtures (no FX).
     *  $refs: the palette of the values that come from one (a step) */
    void loadValues(const QList<SceneValue> &values,
                    const QHash<QPair<quint32, quint32>, int> &refs = QHash<QPair<quint32, quint32>, int>());
    /**
     * Replace the programmer with a look to edit (a scene, a step, a cue):
     * its values, its FX (with none, the FX of before stop: the next update
     * would record them) and the palettes of its values. $fixtures are
     * selected in that order, then (with $others) the other fixtures with
     * values or FX.
     * It is not a clear(): cleared() is not emitted. DMX Total Control:
     * $held, the fixtures it holds still
     */
    void loadState(const QMap<QPair<quint32, quint32>, uchar> &values, const QList<quint32> &fixtures,
                   const QList<FXScene::Layer> &fx, const QHash<QPair<quint32, quint32>, int> &refs, bool others = true,
                   const QSet<quint32> &held = QSet<quint32>());
    /** Put $parts of a look over what the programmer holds (the FX, instead
     *  of its FX): the rest of it stays, and the selection (none: what
     *  came). @return false: the look has none */
    bool loadParts(const QMap<QPair<quint32, quint32>, uchar> &values, const QList<FXScene::Layer> &fx,
                   const QHash<QPair<quint32, quint32>, int> &refs, const QStringList &parts);
    QList<quint32> selectionIds() const;
    /** The fixtures with values: the selected ones in selection order, then the others */
    QList<quint32> valueFixturesInOrder() const;
    QList<quint32> fixturesInOrder(const QMap<QPair<quint32, quint32>, uchar> &values) const;

    /*********************************************************************
     * FX: waves on the parameters of the selection, played live
     * on top of the programmer values (their base) and recorded with them
     *********************************************************************/
    /** The FX of the programmer: [{ index, param, count, ...layer }] */
    QVariantList fxLayers() const;
    /** The scene that plays them (the speed of the movement of the SHOW goes there too) */
    FXScene *fxScene() const;
    /** The parameters of the selection an FX can move:
     *  [{ key, name, group, colour, active }], pan/tilt together first */
    QVariantList fxParams() const;
    /** The parameter last touched (where the FX panel opens) */
    QString lastParam() const;
    Q_INVOKABLE void setLastParam(const QString &param);

    /** The FX of $param on the selection, with "active", "count" and "sets". Its
     *  shape is the one of the first selected fixture; "partial": the FX has
     *  other fixtures; "ownCount", "ownSelected": the fixtures (selected ones)
     *  that do the shape, size, direction or phase their own way. DMX Total
     *  Control: "rows", its fixtures in the order of the effect
     *  (FxTools::fixtureRows); "offsetCount", "offsetSelected": the fixtures
     *  (selected ones) with a shift or a delay. "spans": how many FX of
     *  $param the selection is on (the first one is shown; "partial", the
     *  counts, "rows" and "mirror" are of all of them, "linked" when they
     *  all are, "linkedOthers" when one is linked to an FX not among them) */
    Q_INVOKABLE QVariantMap fxOf(const QString &param) const;
    /** Change (or start) the FX of $param on the selection. An FX stays one, on
     *  one clock: the shape, size and direction (FxTools::ownKeys) go to the
     *  selected fixtures only, the speed and the timing to the whole FX and
     *  its link group. DMX Total Control: a selection over several FX of
     *  $param changes each one of them; the selected fixtures in none join
     *  the first one. "linked" puts them in one link group, or takes them
     *  out of theirs; "bpmScale" multiplies the BPM of each one (1/2, x2) */
    Q_INVOKABLE void setFx(const QString &param, const QVariantMap &props);
    /** DMX Total Control: the fixtures of each FX of $param the selection is
     *  on go in the order of their numbers in the patch (their places in the
     *  wave, the sets and the mirror follow it); the FX that share their
     *  places with it (m_sharedPlaces) too */
    Q_INVOKABLE void sortFxByNumber(const QString &param);
    /** DMX Total Control: the FX of $param the selection is on become one, the
     *  first one, with the selected fixtures in none of them: each fixture
     *  keeps what it did as its own */
    Q_INVOKABLE void mergeFx(const QString &param);
    /** The selected fixtures of the FX of $param do what the FX does again
     *  (their shift and delay stay) */
    Q_INVOKABLE void resetFxOwn(const QString &param);
    /** DMX Total Control: the shift (degrees) or the delay (ms) of a fixture
     *  of the FX of $param on the selection ($key: FxTools::offsetKeys) */
    Q_INVOKABLE void setFxOffset(const QString &param, quint32 fixtureId, const QString &key, int value);
    /** Spread $key over the selected fixtures of the FX of $param, in the
     *  order of the effect: 0 on the first, $last on the last */
    Q_INVOKABLE void fanFxOffset(const QString &param, const QString &key, int last);
    /** The selected fixtures of the FX of $param lose their shift and delay */
    Q_INVOKABLE void clearFxOffsets(const QString &param);
    /** Stop the FX of $param on the selection: the selected fixtures leave
     *  it, and every FX of its link group */
    Q_INVOKABLE void stopFx(const QString &param);
    /** DMX Total Control: stop the FX $index of fxLayers() and its whole link
     *  group, all their fixtures (the selection stays as it is) */
    Q_INVOKABLE void stopFxAt(int index);
    Q_INVOKABLE void stopAllFx();
    /** Select the fixtures of an FX of the programmer and open its parameter */
    Q_INVOKABLE void selectFx(int index);
    /** How many sets the selection makes with the grouping of the FX of $param */
    Q_INVOKABLE int fxSets(const QString &param) const;
    /** Each fixture of the FX of $param at $cyclePos, for a preview (blind
     *  too). DMX Total Control: of the FX the selection is on that go on
     *  the clock of the first one (its link group) */
    Q_INVOKABLE QVariantList fxPreview(const QString &param, qreal cyclePos) const;
    /** The same as it goes out while it plays (FXScene::livePreviewLayer) */
    Q_INVOKABLE QVariantList fxLivePreview(const QString &param, qreal cyclePos) const;

    QList<FXScene::Layer> fxLayerList() const;
    /** DMX Total Control: its FX with one by parameter, for a macro: the
     *  fixtures of another FX of a parameter join the first one, each in its
     *  place by number and doing what it did as its own. $otherTiming: whether
     *  one of them went at another speed or timing (the first one's stays) */
    QList<FXScene::Layer> fxLayersByParam(bool *otherTiming = nullptr) const;
    /** A macro on the selection: its layers where the fixtures have the parameter,
     *  and its base values. DMX Total Control: a layer with $looks (by layer;
     *  FxTools::lookAt) gives the selected fixtures with its parameter, in
     *  order, what the one in their place did: their bases (the top-level
     *  ones of its parameters stay out), their own way, their shift and delay.
     *  DMX Total Control: the FX of the selection on a parameter it gives a
     *  base without moving it go. A macro of the factory ($factory) puts a
     *  layer linked to a pan/tilt layer only on the fixtures that move, and
     *  one of $category "position" takes the whole movement (the pan, tilt
     *  and pan/tilt FX of the selection go). A link group with R/G/B and
     *  C/M/Y layers (any macro) keeps the C/M/Y off a fixture with red, green
     *  and blue, and its FX on different fixtures share their places.
     *  DMX Total Control (FX ola B): $onTop («añadir encima»): the other FX
     *  of the selection stay (none goes for a base, nor for the whole
     *  movement); an FX on the same parameter and fixtures is still replaced.
     *  @return how many layers went on */
    int applyFxMacro(const QList<FXScene::Layer> &layers, const QMap<QString, int> &bases,
                     const QList<QList<FxTools::FixtureLook>> &looks = {}, bool factory = false,
                     const QString &category = QString(), bool onTop = false);
    /** DMX Total Control (FX ola B): «Cambiar la forma»: the FX of $param the
     *  selection is on take the shape of $shape and keep the rest (the speed,
     *  the size, the timing, the phase, each fixture's own size, phase,
     *  shift and delay): the mode, or for pan/tilt the figure, its rotation
     *  and its inverts (a fixture inverted against the FX stays so: a mirror
     *  stays one). On the selected fixtures only when the FX has others.
     *  Nothing else changes: no fixture joins, no FX starts. But a dimmer FX
     *  that now only lowers the light (it raised it) takes a dimmer at 0 to
     *  full, and one that now never lowers it (it only lowered it) takes a
     *  dimmer at full to $shape "dimmerBase" (the macro's, else 0), or
     *  nothing would show. @return how many FX changed */
    Q_INVOKABLE int swapFxShape(const QString &param, const QVariantMap &shape);
    /** DMX Total Control: whether the selection is on an FX of $param */
    bool hasFxOn(const QString &param) const;
    /** DMX Total Control: the show the programmer works on */
    Doc *doc() const;
    /** DMX Total Control: what each fixture of $layer does, in its order: the
     *  programmer values of the parameter (pan and tilt for pan/tilt; none for
     *  a virtual dimmer, whose level is the layer's) and its own way */
    QList<FxTools::FixtureLook> fxFixtureLooks(const FXScene::Layer &layer) const;
    /** The selected fixtures that have $param (DMX Total Control: that an FX
     *  can play on) */
    QList<quint32> selectionWith(const QString &param) const;
    /** DMX Total Control: the value $param has on $fixtureId, 0-255: the one
     *  in the programmer, else the default of its channel (-1: it has none) */
    int fxBase(quint32 fixtureId, const QString &param) const;
    /** Start the FX again after everything was stopped */
    void restartFx();
    bool isFxRunning() const;

    /*********************************************************************
     * Console tools: highlight, locate, one fixture at a time
     *********************************************************************/
    bool highlight() const;
    void setHighlight(bool on);
    /** Locate: the selection at full, open white, centred and with an open beam */
    Q_INVOKABLE void locate();
    /** One fixture of the selection at a time */
    Q_INVOKABLE void nextFixture();
    Q_INVOKABLE void previousFixture();
    /** Back to the whole selection after going through it */
    Q_INVOKABLE void allFixtures();
    QVariantMap stepping() const;
    QVariantList stepFixtures() const;
    /** Add $delta (DMX) to the dimmer of the selection, from its value now.
     *  @return how many fixtures have one */
    Q_INVOKABLE int nudgeDimmer(int delta);

    /*********************************************************************
     * Palettes: the values that come from one remember it, so a change of
     * the palette reaches the programmer and the scenes recorded with it
     *********************************************************************/
    void setPalettes(PaletteManager *palettes);
    PaletteManager *palettes() const;
    /** The programmer values, by (fixture, channel) */
    const QMap<QPair<quint32, quint32>, uchar> &valueMap() const;
    /** The palette of each programmer value that comes from one */
    QHash<QPair<quint32, quint32>, int> paletteRefs() const;
    void setPaletteRefs(const QHash<QPair<quint32, quint32>, int> &refs);
    /** Set values that come from palette $paletteId: fixture -> (channel -> value) */
    void applyPaletteValues(const QHash<quint32, QMap<quint32, uchar>> &values, int paletteId);
    /** Release the values of $fixtures that come from palette $paletteId */
    void releasePaletteValues(const QList<quint32> &fixtures, int paletteId);
    /** A value of a palette that changed: it keeps coming from it */
    void setPaletteValue(quint32 fixtureId, quint32 channel, uchar value);
    /** A palette was deleted: its values stay, as plain values */
    void forgetPalette(int paletteId);
    /** The open white of a fixture: dimmer full, shutter open, white (DMX values) */
    QMap<quint32, uchar> openWhite(const Fixture *fixture) const;
    /** The values that mix $color on $fixture (RGB, CMY, white) */
    static QMap<quint32, uchar> colourMix(const Fixture *fixture, const QColor &color);

signals:
    void selectionChanged();
    void channelsChanged();
    void valuesChanged();
    void blindChanged();
    void fadeChanged();
    void historyChanged();
    void fxChanged();
    void fxParamsChanged();
    void lastParamChanged();
    void highlightChanged();
    void aimChanged();
    /** clear() released everything (loading a look into the programmer doesn't emit it) */
    void cleared();
    /** A scene or a step was loaded to edit it (loadScene, loadValues): the
     *  programmer doesn't hold a cue any more. loadState() alone doesn't
     *  emit it (a cue that is loaded sets itself as the one edited) */
    void lookLoaded();
    /** updateScene() saved the programmer in that scene: what shows it
     *  (channels, fixtures) reads it again. Doc says nothing of it */
    void sceneUpdated(quint32 id);
    /** DMX Total Control: something to tell the user (protected special
     *  effects left out of an FX) */
    void message(const QString &text);
    /** DMX Total Control: groups isolated, or not any more, or theirs changed */
    void isolationChanged();
    void pickModeChanged();

private slots:
    void slotFixtureRemoved(quint32 fixtureId);
    /** A fixture changed in the patch (address, universe, mode, options):
     *  its values go where it is now, on the same attributes */
    void slotFixtureChanged(quint32 fixtureId);
    void slotDocCleared();
    void slotFunctionStarted(quint32 id);
    /** A cuelist went to a cue (MasterTimer::cueStarted): the live edits it takes back */
    void slotCueStarted(quint32 functionId, quint32 cueUid);
    void slotSelectionChanged();
    /** DMX Total Control: a fixture became a protected special effect, or
     *  stopped being one */
    void slotProtectionChanged();
    /** DMX Total Control: a group deleted or emptied leaves the isolation;
     *  one that changed may end it (a fixture of the selection no longer in
     *  it) */
    void slotGroupRemoved(quint32 groupId);
    void slotGroupChanged(quint32 groupId);

private:
    QString channelKey(quint32 fixtureId, quint32 channel) const;
    /** The attribute of each channel of a fixture, by function (cached) */
    QStringList keysOf(const Fixture *fixture) const;

public:
    /** The attribute of each channel of $fxi (attributeKey), of the show or not */
    static QStringList attributeKeys(const Fixture *fxi);

private:
    /** Every fixture in the reading order of the plan (PlanOrder); with
     *  groups isolated, only theirs */
    QList<quint32> spatialOrder() const;
    /** DMX Total Control: the fixtures of the groups isolated (each group in
     *  its order, no repeats; those of the show only) */
    QList<quint32> isolatedList() const;
    /** A fixture of the selection (of the show) outside the isolation */
    bool selectionOutsideIsolation() const;
    void setBeam(bool on);
    void notifyValues();
    /** The funnel of every value. DMX Total Control: one on a protected
     *  special effect is kept or not by m_protectedRule. @return whether it
     *  was kept */
    bool setValue(quint32 fixtureId, quint32 channel, uchar value);
    void updateHighlight();
    void setStep(int index);

    /** The FX parameter of a programmer channel key (pan and tilt: "pantilt") */
    QString paramOfKey(const QString &key) const;
    /** The FX of $param on exactly the selection, or (not $exact) on part of it; -1 */
    int fxLayerFor(const QString &param, bool exact) const;
    /** DMX Total Control: every FX of $param the selection is on */
    QList<int> fxLayersFor(const QString &param) const;
    /** fxPreview and fxLivePreview ($live) */
    QVariantList fxPreviewAt(const QString &param, qreal cyclePos, bool live) const;
    /** DMX Total Control: the FX $indexes join one link group: the one of
     *  some of them, else of another FX on the selection, else the one
     *  linked last, else a new one. Those that join take its timing */
    void linkFx(const QList<int> &indexes);
    /** DMX Total Control: a link group no FX has (nor had since the FX were loaded) */
    int newLinkGroup();
    /** $fixtures leave the FX of $param (FX left without fixtures go) */
    void removeFromFx(const QString &param, const QList<quint32> &fixtures);
    /** DMX Total Control: $fixtures leave the FX that move the channels of
     *  $param too (Pan / tilt against Pan or Tilt): the last one takes them */
    void removeFromOverlapping(const QString &param, const QList<quint32> &fixtures);
    /** The base $value of a macro on $param of $fixtureId. DMX Total Control:
     *  a dimmer base on a fixture without a dimmer is the level of the
     *  virtual dimmer of the FX layer $dimmerLayer, once ($virtualSet) */
    void setMacroBase(quint32 fixtureId, const QString &param, int value, int dimmerLayer, bool &virtualSet);
    /** DMX Total Control: the FX of each link group of m_sharedPlaces spread
     *  over the fixtures of all of them (none for an FX that has them all), in
     *  the order of their places; a group with no FX left is forgotten */
    void sharePlaces();
    /** The fixtures whose FX channels (or their fine channels) are in $keys
     *  leave the FX of the programmer. @return true if any did */
    bool releaseFxOn(const QSet<QPair<quint32, quint32>> &keys);
    /** DMX Total Control: the fixtures without a dimmer that a dimmer layer of
     *  $layers dims leave the dimmer FX of the programmer; with $changed, only
     *  the ones whose first emitter is in it. @return true if any did */
    bool releaseVirtualDimmerFx(const QList<FXScene::Layer> &layers,
                                const QSet<QPair<quint32, quint32>> *changed = nullptr);
    /** A cuelist went to a cue: the edits the release mode takes back. The
     *  changed channels are always drained, so that a GO with nothing to
     *  release never releases a later edit */
    void releaseForCue(Cuelist *cuelist);
    /** Release every edit, also what still leaves in its time */
    void releaseAll();
    /** The FX play: the source leaves them their channels, the FX scene gets the layers */
    void syncFx();
    /** The time a fixture takes in a jump: a protected special effect none (it
     *  never goes on firing while it fades) */
    uint fadeOf(quint32 fixtureId) const;
    /** DMX Total Control: the values as the FX scene takes them (its bases) */
    QHash<QPair<quint32, quint32>, uchar> valueHash() const;
    /** DMX Total Control: $layer is a dimmer FX whose virtual dimmer takes its
     *  level from the values (auto): only then FxTools::virtualDimmer reads them */
    static bool autoVirtualDimmer(const FXScene::Layer &layer);

private:
    Doc *m_doc;
    ZoneManager *m_zones;
    GenericDMXSource *m_source;

    QList<quint32> m_selection;
    /** Programmer values by (fixture, channel) */
    QMap<QPair<quint32, quint32>, uchar> m_values;
    /** DMX Total Control: «Fijar» (only fixtures with a pan or a tilt in
     *  m_values) */
    QSet<quint32> m_held;
    /** The ones of $fixtures with a pan or a tilt among $keys */
    QSet<quint32> positioned(const QSet<quint32> &fixtures, const QList<QPair<quint32, quint32>> &keys) const;
    bool m_blind;
    /** From the last previewFrames() */
    QElapsedTimer m_previewClock;
    qint64 m_previewed = 0;
    int m_fade = 0;
    /** The time of what is being set or released now (jump) */
    uint m_fadeNow = 0;

    /** What undo() gives back */
    struct Look
    {
        QMap<QPair<quint32, quint32>, uchar> values;
        QHash<QPair<quint32, quint32>, int> refs;
        QList<FXScene::Layer> fx;
        QSet<int> shared;
        QSet<quint32> held;
        bool operator==(const Look &other) const
        {
            return values == other.values && refs == other.refs && fx == other.fx && held == other.held;
        }
    };
    Look look() const;
    /** Only what changes is sent: the rest goes on without a blink */
    void putLook(const Look &look);
    QString changeText(const Look &from, const Look &to) const;
    QString step(QList<Look> &from, QList<Look> &to);
    /** The last look that settled, and those before and after it */
    Look m_settled;
    QList<Look> m_undo, m_redo;
    /** From the last change to a step */
    QTimer m_settle;
    QString m_releaseMode;

    /** The FX of the programmer: a scene that is not in the show */
    FXScene *m_fx;
    QList<FXScene::Layer> m_fxLayers;
    /** The channels the FX move (the source doesn't send them) */
    QSet<QPair<quint32, quint32>> m_fxChannels;
    QString m_lastParam;
    /** DMX Total Control: the link group "Link" made or joined last (the
     *  next "Link" on other fixtures joins it), and the last one given */
    int m_linkGroup = 0;
    int m_lastLink = 0;
    /** DMX Total Control: the link groups of a macro whose FX went on
     *  different fixtures (RGB pars and CMY heads): they share the places of
     *  all of them, so one wave or one chase goes over the selection */
    QSet<int> m_sharedPlaces;

    PaletteManager *m_palettes;
    /** The palette each value comes from */
    QHash<QPair<quint32, quint32>, int> m_paletteRefs;

    /** Highlight: a source over everything (Override) */
    GenericDMXSource *m_highlightSource;
    bool m_highlight;
    /** Going through the selection: the whole one, and where we are */
    QList<quint32> m_stepBase;
    int m_stepIndex;
    bool m_inStep;
    /** The selections before and after this one (never empty ones), and this
     *  one: what slotSelectionChanged() compares */
    QList<QList<quint32>> m_trailBack, m_trailForward;
    QList<quint32> m_trailNow;
    void takeTrail(QList<QList<quint32>> &from, QList<QList<quint32>> &to);
    /** DMX Total Control: the groups isolated on the plan, in their order */
    QList<quint32> m_isolated;
    /** DMX Total Control: «Sumar» ("add"), «Quitar» ("remove") or "" */
    QString m_pickMode;
    /** keysOf() by fixture, with the mode they were made for */
    mutable QHash<quint32, QPair<const void *, QStringList>> m_keyCache;
    /** The attribute of each channel of the fixtures with values, when their
     *  values were set: a fixture that changes mode keeps them on the same
     *  attributes (its dimmer may be on another channel now) */
    QHash<quint32, QStringList> m_valueKeys;

    /** The fan of a channel, by its key: the channels it moves (fixture and
     *  channel, in order), what each one had and what it wrote */
    struct ChannelFan
    {
        qreal amount = 0.0;
        QString mode = QStringLiteral("spread");
        QList<QPair<quint32, quint32>> channels;
        QList<uchar> bases, written;
        /** Whether the programmer held it: closed, what had nothing has
         *  nothing again */
        QList<bool> had;
    };
    QHash<QString, ChannelFan> m_fans;
    /** The channels a fan of $key moves now, in the order of the selection */
    QList<QPair<quint32, quint32>> fanChannels(const QString &key) const;
    /** Whether there is a fan of $key and it's still what they have */
    bool fanHolds(const QString &key) const;
    void applyFan(ChannelFan &fan);

    /** The fan of the position: the fixtures it moves (in order), where
     *  each one was (its centre), what it wrote (moved since: it's gone) */
    qreal m_fanPan = 0.0;
    qreal m_fanTilt = 0.0;
    QString m_fanMode = QStringLiteral("spread");
    QList<quint32> m_fanFixtures;
    QHash<quint32, QPointF> m_fanBases;
    QHash<quint32, QPointF> m_fanWritten;
    /** The fixtures of the selection with a position, in its order */
    QList<quint32> positionedSelection() const;
    /** Whether the fan is still what the fixtures have */
    bool fanHolds() const;
    /** The fan on the fixtures, from their centres */
    void applyPositionFan();
    /** The position of one fixture, without telling (the fan writes them all);
     *  with onlyMoves, only the axes that change */
    void writePosition(quint32 fixtureId, qreal x, qreal y, bool onlyMoves = false);

    /** Follow: the patch, what aim() gives, where each head aimed (degrees) */
    PatchManager *m_patch = nullptr;
    QVariantMap m_aim;
    QHash<quint32, QPointF> m_aimAngles;
    /** What writeAim wrote: changed another way (a palette, a fader), the heads aim no more */
    QHash<QPair<quint32, quint32>, uchar> m_aimWritten;
    bool aimHolds() const;
    /** The position was set another way: no aim */
    void dropAim();
    /** Everything on the plan moved by $dx, $dy (mm) with a side of the
     *  stage: the point too, the same spot of the real stage */
    void shiftAim(qreal dx, qreal dy);
    /** Pan and tilt of one fixture as they leave it (0..1 of their travel):
     *  through the inversions, limits and swap of the patch */
    void writeAim(quint32 fixtureId, qreal pan, qreal tilt);

    /*********************************************************************
     * DMX Total Control: protected special effects (CO2, flames, sparks,
     * confetti). The output never sends what the programmer gives them, so
     * what it shows and records must not say otherwise: a value on one is
     * kept only from a selection of only them (to program a scene of them)
     * or from a look that is loaded; an FX, the highlight and a snapshot
     * leave them out
     *********************************************************************/
    /** Selection: kept unless the selection has other fixtures; Skip: never
     *  kept; Keep: always kept */
    enum class ProtectedRule { Selection, Skip, Keep };
    ProtectedRule m_protectedRule = ProtectedRule::Selection;
    bool isProtected(quint32 fixtureId) const;
    /** $fixtures have one that is not protected */
    bool hasUnprotected(const QList<quint32> &fixtures) const;
    /** The selection has one that is not protected (cached for the
     *  selection it was worked out for, until the protection changes) */
    bool selectionMixed() const;
    mutable QList<quint32> m_mixedFor;
    mutable bool m_mixed = false;
    mutable bool m_mixedValid = false;
    /** The selected protected fixtures that have $param: an FX leaves them out */
    int protectedWith(const QString &param) const;
    /** "%n protected special effect(s) left out of the FX" */
    void tellLeftOut(int count);
    /** The index in the FX scene of each FX of m_fxLayers (-1: only
     *  protected fixtures, it doesn't play) */
    QVector<int> m_fxPlayIndex;

    /*********************************************************************
     * Parte 2 · 1: a stand-in of several channels (its definition missing,
     * Fixture::isDarkOnly) only gets the values of a look loaded to edit
     * (saved again, its scene keeps them); nothing else of the programmer
     * lights it: no level, colour, beam, palette, highlight nor FX. Its
     * channels aren't listed
     *********************************************************************/
    /** Is $key in one of $parts? */
    bool isIn(const QPair<quint32, quint32> &key, const QStringList &parts) const;
    /** A look is being loaded (loadState) */
    bool m_lookLoading = false;
    /** The stand-ins that got values: given their definition (the same
     *  channels), they keep them by channel number */
    QSet<quint32> m_standIns;
};

#endif
