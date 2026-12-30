/*
  DMX Total Control
  showsurface.h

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

#ifndef SHOWSURFACE_H
#define SHOWSURFACE_H

#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QVariant>
#include <QColor>
#include <QHash>
#include <QSet>
#include <QList>
#include <QPair>
#include <QTimer>
#include <memory>
#include <vector>

class QXmlStreamReader;
class QXmlStreamWriter;
class ZoneManager;
class LiveMixer;
class DtcCore;
class Function;
class Zone;
class Doc;

#define KXMLDTCSurface QStringLiteral("Surface")

/**
 * The SHOW screen: each page is made of
 * sections that tile the screen. A section can be split in two halves, side
 * by side or one above the other, and so on. Each section shows one thing:
 *
 *  "buttons"  a table of buttons (cols x rows), one button per cell
 *  "faders"   a row of faders (cols), one fader per cell
 *  "group"    the panel of a group of scenes (zoneId)
 *  "groups"   every group side by side
 *  "clock"    time and date
 *  "timer"    a stopwatch or a countdown (mode, minutes)
 *  "bpm"      the rhythm: GO and Stop of the scene buttons, BeatGO
 *  "notes"    text for the show (text, fontSize)
 *  "running"  the scenes playing, with their stop buttons
 *  "monitor"  the DMX levels of a universe (universe)
 *  "dials"    a table of dials (cols x rows): fader items, or incremental
 *             wheels ("encoder": true, "step" in % per notch)
 *  "colour"   a colour wheel for a fixture group (groupId, -1 all)
 *  "xy"       an XY grid for the pan and tilt of a fixture group (groupId, -1 all)
 *  "image"    a picture (image: a file, fit: "fit" | "fill")
 *  "playbacks" a row of playbacks (cols of them, from the playback "first",
 *             0-based) of a playback page (playbackPage, -1 follows the
 *             current page), with their Back and Flash buttons and the cue
 *             lines (showBack, showFlash, showCue)
 *  "palettes" (barra de pestañas · ola 4) the palettes of «Programar» in big
 *             buttons (cols of them a row), of every class (paletteType "")
 *             or of one ("intensity", "position", "colour", "beam", "all"),
 *             with the fixture groups above them: each button puts its
 *             palette on the group chosen, or takes it off, live (as a
 *             palette button). The group chosen is live, not saved
 *             (paletteGroup); groupId is the one it starts at (-1: the
 *             fixtures each palette was recorded on)
 *  "empty"    nothing yet
 *
 * Any section can have a "background", a colour "#rrggbb" (none or empty: the
 * one of the theme): the SHOW and the phone tint the section with it.
 *
 * Pages are given to QML as trees of maps: a split is
 * { id, split: "h"|"v", ratio, a, b }, a section is { id, split: "none",
 * type, title, ..., items: { "<cell>": item } }.
 *
 * A button item: action "scene" (functionId, mode "toggle"/"flash"; played in
 * its group when it has one), "next", "previous", "release" (zoneId, -1 = all
 * groups), "blackout", "stopAll", "tap", "beatgo", "recoverStopped" (what
 * Stop all stopped plays again, in its 10 s), "fadeToBlack" (time: ms, 3000
 * by default; pressed again, Blackout at once), "armEffects" (mode
 * "toggle"/"on"/"off": arms or disarms the special effects; lit while
 * armed), "showStop" (held a second, it puts or takes away the show stop;
 * its release lets go of the hold), "map" (map: any target of
 * the mappings, ControlMapper; the GO, Back, go to a cue and Release of a
 * cuelist are playback targets with its functionId, and cue for the go to);
 * label, color, key, icon (a glyph), image (a file).
 * A fader item drives one or more targets: "targets" is a list of
 * { target, ... }: "grandMaster", "group" (zoneId: its master), "scene"
 * (functionId: up from zero starts it, down to zero stops it, in between its
 * intensity), "sceneDimmer" (functionId: the dimmer of the scene, whoever
 * plays it; it never starts or stops it), "sceneSpeed" (functionId),
 * "sceneSize" and "scenePhase" (functionId: the live size of its FX, 0 to
 * 200 %, and their live phase, 0 to 359 degrees),
 * "sceneRun" (functionId: a scene and its speed: up from the end that stops
 * it starts it, as a scene fader does, and the travel is its speed, x0.1 to
 * x10, for that run only: stopped, it plays at its own speed again),
 * "mixerDimmer" (mixerId), "moveSpeed" (groupId: the speed of the movement
 * of a fixture group, -1 all the moving heads: their pan/tilt FX and the
 * steps that move them, x0.1 to x10), "bpm", "cueSpeed" (the speed of every
 * cuelist, x0.1 to x10), "map" (map: a fader
 * target of the mappings). Older items have a single "target" with its keys.
 * "min", "max" (0-100 %) and "invert": the part of what it drives that the
 * travel covers (faders and dials). "flash": a button under the fader puts it
 * at the top of its travel while pressed (default true).
 * Everything runs here (the remote control uses it too).
 */
class ShowSurface : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantList pages READ pages NOTIFY pagesChanged)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY pagesChanged)
    /** Changes whenever something the controls show may have changed (running scenes, masters) */
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)
    /** The page the SHOW shows (where Alt+click puts new controls) */
    Q_PROPERTY(int currentPage READ currentPage WRITE setCurrentPage NOTIFY currentPageChanged)
    /** Changes whenever a timer starts, pauses, resets or goes */
    Q_PROPERTY(int timerRevision READ timerRevision NOTIFY timersChanged)
    /** (barra de pestañas · ola 3) The pages fixed on the tab bar of the
     *  program: their IDs, in the order of their tabs. Saved with the show */
    Q_PROPERTY(QStringList pinned READ pinned NOTIFY pagesChanged)
    /** The edits of the pages: { canUndo, canRedo, undo, redo (what each one
     *  would take or bring) }. In memory, up to 100; the changes of a moment
     *  are one (a split dragged) */
    Q_PROPERTY(QVariantMap history READ history NOTIFY historyChanged)

public:
    /** Controls that change cells: { section, cell } to { section, cell } */
    using Moves = QHash<QPair<QString, int>, QPair<QString, int>>;

    ShowSurface(Doc *doc, ZoneManager *zones, QObject *parent = nullptr);
    ~ShowSurface();

    /*********************************************************************
     * Pages and sections
     *********************************************************************/
    /** [{ id, name, root }] */
    QVariantList pages() const;
    int pageCount() const;

    /** A page with a single section of $type ("buttons" by default) */
    Q_INVOKABLE int addPage(const QString &name = QString(), const QString &type = QString());
    Q_INVOKABLE void renamePage(int page, const QString &name);
    Q_INVOKABLE void removePage(int page);
    Q_INVOKABLE void movePage(int from, int to);

    /** (barra de pestañas · ola 3) Each page has an ID of its own ("p12"),
     *  unique in the show and kept in the file: a tab of the bar and a
     *  mapping «Página del SHOW» follow their page wherever it moves.
     *  The ID of the page $page ("": none) */
    Q_INVOKABLE QString pageId(int page) const;
    /** The index of the page $id (-1: none) */
    Q_INVOKABLE int pageIndex(const QString &id) const;
    QStringList pinned() const;
    Q_INVOKABLE bool isPinned(const QString &id) const;
    /** The IDs the last show opened had to give its pages (it had none: saved
     *  by 1.1.2 or before; or a wrong one): a mapping that names one of them
     *  meant another page (ControlMapper::settleShowPages) */
    QStringList pagesMadeAtLoad() const;
    /** The page $id fixed on the tab bar (its tab after the other ones fixed
     *  there), or taken off it (the page stays) */
    Q_INVOKABLE void setPinned(const QString &id, bool pinned);
    /** The tab of the page $id one place up (-1) or down (1) among the pages
     *  fixed on the bar */
    Q_INVOKABLE void movePinned(const QString &id, int delta);
    /** A new page from a template, at the end: "stage" (the stage manager: a
     *  clock and a countdown, the notes and what plays), "effects" (the
     *  special effects: arm them, the show stop and the fade to black, and a
     *  button for each scene that fires one, played while it is pressed),
     *  "mixer" (the live mixer, and the grand master and the masters of the
     *  groups), "palettes" (ola 4: a palettes section, every class, on their
     *  own fixtures at the start). @return its index, -1 for a template
     *  there isn't */
    Q_INVOKABLE int addTemplatePage(const QString &kind);

    /** Split a section in two halves: "h" side by side, "v" one above the other.
     *  @return the ID of the new (empty) half */
    Q_INVOKABLE QString splitSection(int page, const QString &sectionId, const QString &orientation);
    /** Remove a section: the other half of its split takes the space */
    Q_INVOKABLE void removeSection(int page, const QString &sectionId);
    /** Where the divider of a split is, 0.1 .. 0.9 */
    Q_INVOKABLE void setSplitRatio(int page, const QString &splitId, qreal ratio);
    /** Merge $props into a section (type, title, cols, rows, zoneId...).
     *  Changing the type keeps the items only between buttons, faders and
     *  dials, with what they drive where the new kind can drive it: a scene,
     *  and the group of a next, previous or release button as its master
     *  (faders and dials keep everything) */
    Q_INVOKABLE void updateSection(int page, const QString &sectionId, const QVariantMap &props);
    Q_INVOKABLE QVariantMap section(int page, const QString &sectionId) const;

    /** Merge $props into the item of a cell, creating it with the defaults of its section */
    Q_INVOKABLE void setItem(int page, const QString &sectionId, int cell, const QVariantMap &props);
    Q_INVOKABLE void clearItem(int page, const QString &sectionId, int cell);
    /** Swap the items of two cells of a section */
    Q_INVOKABLE void moveItem(int page, const QString &sectionId, int from, int to);
    /** ... to the cell $to of the section $toSection of the page: a button on
     *  a fader is the fader of its scene, and back. @return false when one
     *  of the two can't be there (nothing moves) */
    Q_INVOKABLE bool moveItemTo(int page, const QString &sectionId, int from, const QString &toSection, int to);
    /** A copy of $item, of a section of $type, in the cell $cell (in the
     *  place of what it has), without its key. @return false when it can't be there */
    Q_INVOKABLE bool pasteItem(int page, const QString &sectionId, int cell, const QVariantMap &item, const QString &type);
    Q_INVOKABLE QVariantMap item(int page, const QString &sectionId, int cell) const;
    /** One colour for every button, fader or dial of a table section, in one
     *  change (its empty cells stay empty). @return how many items changed */
    Q_INVOKABLE int setItemsColour(int page, const QString &sectionId, const QString &color);

    /** Fill a buttons section with the scenes of a group, in order. @return how many */
    Q_INVOKABLE int fillWithGroup(int page, const QString &sectionId, quint32 zoneId);

    /** A first page from the groups of the show: the groups, masters and the clock */
    Q_INVOKABLE int buildFromGroups();

    /** Section types and their default settings */
    Q_INVOKABLE static QVariantMap sectionDefaults(const QString &type);
    Q_INVOKABLE static QVariantMap itemDefaults(const QString &sectionType);

    void clear();

    /*********************************************************************
     * Playback
     *********************************************************************/
    Q_INVOKABLE void press(const QVariantMap &item);
    Q_INVOKABLE void release(const QVariantMap &item);
    /** A right click on a button: what it plays stops, whatever the mode of
     *  the buttons (GO or Stop): its scene (not one a fader holds up), its
     *  group (next, previous, release), its playback, its palette. The
     *  others (blackout, Stop all, tap, BeatGO) do nothing */
    Q_INVOKABLE void stop(const QVariantMap &item);
    /** Whether a button is lit: its scene runs */
    Q_INVOKABLE bool isActive(const QVariantMap &item) const;
    /** The automatic label of a "map" button: "GO · Song 1", "Song 1 · cue
     *  2.5" for the cuelist actions, else what the mappings call the target */
    Q_INVOKABLE QString mapLabel(const QVariantMap &target) const;
    /** The target of the mappings a button is, as learning it makes it: its
     *  action with its keys and its mode (a scene or a blackout in flash
     *  mode flashes, a palette toggles or flashes, the arming toggles, arms
     *  or disarms), the target of a "map" button. Empty for a button that
     *  does nothing a mapping can */
    Q_INVOKABLE static QVariantMap mappingTargetOf(const QVariantMap &item);
    /** The colour a button shows, as saved ("#rrggbb", lower case): its own,
     *  else the one of its action (the arming red, the show stop yellow, the
     *  rest blue). The LED of a pad learnt from it takes it (ControlMapper) */
    Q_INVOKABLE static QString buttonColour(const QVariantMap &item);
    /** The buttons of the SHOW, page by page, section by section, cell by
     *  cell (those its table shows): [{ page, pageName, section, cell, item }].
     *  $hidden: after them in each section, those of the cells its table no
     *  longer shows (kept, hidden), with { hidden: true } */
    QList<QVariantMap> buttonItems(bool hidden = false) const;

    /** Faders and dials: their position, 0..1. Every target of the item
     *  follows, within the range of the item ("min", "max" 0-100 %, "invert",
     *  as the mappings: ControlMapper::rangeOf); at the end of the travel
     *  where the value is lowest (the bottom, the top when inverted) a scene
     *  or playback fader stops it, whatever the minimum */
    Q_INVOKABLE void setLevel(const QVariantMap &item, qreal level);
    /** The position of a fader, 0..1, from the value of its first target (a
     *  value out of the range is at the end of it) */
    Q_INVOKABLE qreal level(const QVariantMap &item) const;
    /** The value of the first target of a fader, 0..1, as it is: its text */
    Q_INVOKABLE qreal value(const QVariantMap &item) const;
    /** Where $value (0..1, a value of the targets) is on the fader, 0..1 */
    Q_INVOKABLE qreal positionOf(const QVariantMap &item, qreal value) const;
    /** An encoder: $notches steps of the item's "step" (% of the value,
     *  default 2) up or down its range; turned up, a stopped scene starts at
     *  the minimum */
    Q_INVOKABLE void stepLevel(const QVariantMap &item, int notches);
    /** Flash: the values of the targets as they are, and back to them
     *  exactly (also out of the range of the fader). The A/B fader of a
     *  playback has no value to give back: { "playbackFlash": true }, the
     *  flash of the playback flashFader() gives it, which restoreLevels()
     *  lets go of */
    Q_INVOKABLE QVariantList holdLevels(const QVariantMap &item) const;
    Q_INVOKABLE void restoreLevels(const QVariantMap &item, const QVariantList &levels);
    /** The Flash of a fader, pressed: its targets at the top of the travel
     *  (setLevel(item, 1)), and what restoreLevels() gives back
     *  (holdLevels()). On an A/B fader of a playback a level is a travel (a
     *  GO): it gets the flash of the playback instead, at full while
     *  pressed with its attack and decay, as its own Flash button */
    Q_INVOKABLE QVariantList flashFader(const QVariantMap &item);
    /** The targets of a fader item (older items: their single target) */
    Q_INVOKABLE static QVariantList faderTargets(const QVariantMap &item);
    /** A fader or dial whose targets are all speeds (of the movement, of
     *  scenes, scenes and their speed): x0.1 to x10, x1 in the middle */
    Q_INVOKABLE static bool isSpeed(const QVariantMap &item);
    /** A fader or dial whose targets are all the live size, or all the live
     *  phase, of scenes: "sceneSize" (0 to 200 %) or "scenePhase" (0 to 359
     *  degrees); empty: anything else */
    Q_INVOKABLE static QString fxControl(const QVariantMap &item);
    /** Where a double click puts a fader or a dial (0..1): the BPM at 90, the
     *  size of an FX at 100 %, a speed at x1 (or the nearest end of its range; one that plays a scene
     *  plays it, off the end that stops it), anything else at the bottom */
    Q_INVOKABLE qreal resetLevel(const QVariantMap &item) const;

    /** The dimmer of a scene ("sceneDimmer" targets), 0..1: it scales the
     *  scene whoever plays it (its group, a playback, a button, a super
     *  scene) and never starts or stops it. Saved with the show; it lives
     *  while a fader or dial is on it (pruneSceneDimmers) */
    void setSceneDimmer(quint32 functionId, qreal dimmer);
    qreal sceneDimmer(quint32 functionId) const;

    /** Whether a fader or dial of the SHOW holds $fid up ("scene",
     *  "sceneRun"): only that fader, at the bottom, stops it (not its group,
     *  its button, releasing the groups or Stop all) */
    Q_INVOKABLE bool holds(quint32 fid) const;
    /** The scenes faders hold up, in their groups or on their own */
    QSet<quint32> heldScenes() const;
    /** The scenes flash buttons hold pressed now (on the computer or a
     *  phone): Stop all doesn't keep them to bring them back */
    QSet<quint32> flashScenes() const;

    /** Something the controls show changed with no signal of its own (the
     *  speed of a scene in no group, from a mapping): they read it again */
    void refresh();

    /** The mixer the "mixerDimmer" targets drive */
    void setMixer(LiveMixer *mixer);
    /** The core: blackout, tap, the programmer (colour wheels, XY grids), the mappings */
    void setCore(DtcCore *core);

    int currentPage() const;
    void setCurrentPage(int page);

    /** Colour wheels and XY grids: live edits of the programmer on the fixtures of the section */
    Q_INVOKABLE void setColour(int page, const QString &sectionId, const QColor &colour);
    Q_INVOKABLE QColor colour(int page, const QString &sectionId) const;
    Q_INVOKABLE void setXY(int page, const QString &sectionId, qreal x, qreal y);
    /** { x, y, available } */
    Q_INVOKABLE QVariantMap xy(int page, const QString &sectionId) const;
    /** Release the colour or the position the section gave (the scenes show
     *  again); a palettes section: its palettes off the group chosen. Any
     *  other section: nothing */
    Q_INVOKABLE void releaseSection(int page, const QString &sectionId);

    /** (barra de pestañas · ola 4) Palettes sections. The fixture group their
     *  palettes go on now: the one chosen live, else the one it starts at
     *  (groupId); -1 (their own fixtures) for a group that isn't there (or
     *  belongs to a colour effect) and for a section that isn't one */
    Q_INVOKABLE int paletteGroup(int page, const QString &sectionId) const;
    /** Choose the group (-1: their own fixtures) the palettes of the section
     *  go on: live, the same for the SHOW and every phone, never saved (not
     *  a change of the show); back to its groupId with another show, or when
     *  its groupId or its type changes. A group that isn't there: nothing */
    Q_INVOKABLE void setPaletteGroup(int page, const QString &sectionId, int groupId);
    /** Its buttons, in the order of the palettes (by class and number), of
     *  its class only: [{ id, type, name, code, color (the colour of its
     *  button: paletteColour), applies (it goes on a fixture of the group
     *  chosen: PaletteManager::canGoLive), item (a palette button on that
     *  group, its name for a label: press, stop, isActive, mappingTargetOf
     *  take it) }]. Whether each one is on: isActive of its item (it isn't
     *  here: they are read again only when the group, the palettes, the
     *  patch or the section change) */
    Q_INVOKABLE QVariantList paletteButtons(int page, const QString &sectionId) const;
    /** A palette of the section pressed (the phone): one paletteButtons
     *  lists that applies, as its button; another one: nothing */
    Q_INVOKABLE void pressPalette(int page, const QString &sectionId, int paletteId);
    /** The colour of the button of a palette (a map of
     *  PaletteManager::palettes): its own (colour and «Todo» palettes keep
     *  one), else the one of its class, as «Programar» shows them */
    static QString paletteColour(const QVariantMap &palette);

    /** Alt+click: a control on the SHOW page for a target of the mappings, in the
     *  first free cell of a section of its kind (a new one if there is none).
     *  A playback of the current page (pbPage -1) is stored with its page.
     *  @return { page, section, cell }, or an empty map */
    Q_INVOKABLE QVariantMap addFromTarget(const QVariantMap &target, int page = -1);

    int revision() const;

    /*********************************************************************
     * Timers
     *********************************************************************/
    /** The timer sections (by section ID: the IDs are of the whole show)
     *  count here, for the SHOW and the phones alike: they keep counting on
     *  another page, and they start again at zero with another show. Not
     *  saved */
    Q_INVOKABLE bool timerRunning(const QString &sectionId) const;
    /** The time counted, in ms */
    Q_INVOKABLE double timerElapsed(const QString &sectionId) const;
    /** Start or pause a timer section (nothing for another section) */
    Q_INVOKABLE void timerToggle(const QString &sectionId);
    /** Back to zero, paused */
    Q_INVOKABLE void timerReset(const QString &sectionId);
    int timerRevision() const;
    /** The ms of the clock the timers count on, since the program started */
    qint64 clock() const;
    /** When a running timer would have started on the clock had it never
     *  paused: clock() - timerElapsed(), the same while it runs */
    qint64 timerOrigin(const QString &sectionId) const;
    bool anyTimerRunning() const;

    /*********************************************************************
     * Parte 2 · 2: what the SHOW holds live (the live snapshot), and back
     * after a crash (showsurfacelive.cpp)
     *********************************************************************/
    /** { page, held: [{ fid, type, name, zone (-1: of no group), level (the
     *  level a fader gives it, when one does), speed (of its run, when a
     *  fader gave it one), paused (on its own, not by «Pausar todo») }],
     *  moveSpeeds: [{ group, level }] (the last one moved last),
     *  sceneDimmers: [{ fid, type, name, dimmer }] (below 1), timers: [{
     *  section, running, originMs (running: when it would have started had
     *  it never paused, ms since 1970) or elapsedMs (paused) }] }, in ID
     *  order. $epochAtClock: the wall clock (ms since 1970) of clock() 0;
     *  the scenes of $flashes are not in held (a flash plays while pressed) */
    QJsonObject liveState(qint64 epochAtClock, const QSet<quint32> &flashes = QSet<quint32>()) const;
    /** $fid held up again by its fader, faded in in $fadeMs: at $level
     *  (below 0: none) and at the $speed of its run (0: none), in its group
     *  if it has one. False when no fader or dial of the SHOW plays it any
     *  more (nothing would let it go) */
    bool restoreHold(quint32 fid, qreal level, qreal speed, uint fadeMs);
    /** The movement speed faders at their levels, in that order (the last
     *  one moved last); a fixture group that isn't there is left out.
     *  @return how many */
    int restoreMoveSpeeds(const QList<QPair<int, qreal>> &levels);
    /** A timer section counting from $elapsedMs (running) or paused at it.
     *  False for a section that isn't a timer */
    bool restoreTimer(const QString &sectionId, bool running, qint64 elapsedMs);
    /** (w2fix) The Flash of a fader (flashFader(), the computer or the
     *  phone) is held now, until its restoreLevels(): what it lifts (a scene
     *  at full, the grand master, a master, the BPM...) plays only while it
     *  is held, and the live snapshot writes nothing new meanwhile. One held
     *  longer than kFaderFlashMaxMs counts no more (a release lost) */
    bool faderFlashHeld() const;
    static constexpr int kFaderFlashMaxMs = 120000;
    /** Tests: that time */
    void setFaderFlashMaxMsForTest(int ms) { m_faderFlashMaxMs = ms; }

    /** The pictures of the SHOW (picture sections and buttons), as saved:
     *  paths or file URLs */
    QStringList images() const;
    /** The picture saved as $from is $to now. @return how many changed */
    int replaceImage(const QString &from, const QString &to);

    /*********************************************************************
     * Load & Save
     *********************************************************************/
    /** $add: after the pages there are (those of another show: ShowParts) */
    bool loadXML(QXmlStreamReader &root, bool add = false);
    /** The highest ID given to a page or a section */
    int lastId() const { return m_lastId; }

    QVariantMap history() const;
    /** The pages as they were, with their IDs: what was mapped to them is on
     *  them again. @return false with nothing to undo (or redo) */
    Q_INVOKABLE bool undo();
    Q_INVOKABLE bool redo();
    /** The pages of now are an edit, if they changed (said by itself when
     *  they rest) */
    void settle();
    /** Nothing to undo from here: other pages were loaded, or what the ones of
     *  before named may be gone (its ID, another's) */
    void forgetHistory();

    bool saveXML(QXmlStreamWriter *doc) const;

signals:
    void pagesChanged();
    void revisionChanged();
    void currentPageChanged();
    /** Alt+click put a control on the SHOW: { page, section, cell, pageName } */
    void controlAdded(const QVariantMap &where);
    /** The show was closed (another one opens): what the controls held is gone */
    void cleared();
    void timersChanged();
    void historyChanged();
    /** Controls went to other cells (told before pagesChanged; an undo tells
     *  the way back) */
    void cellsMoved(const ShowSurface::Moves &moved);

private slots:
    void slotChanged();
    void slotZonesChanged();
    /** Playback pages moved or one was deleted: the rows of playbacks fixed
     *  on a page and the controls bound to a slot of a page follow it (a
     *  deleted page: the row follows the current page, the controls
     *  ControlMapper::followPlaybackPages) */
    void slotPlaybackPagesRenumbered(const QList<int> &newIndexes, const QHash<int, quint32> &removedSlots);
    /** A scene of no group a fader drives runs or stops (engine signals) */
    void slotFunctionRunning(quint32 fid);
    void slotFunctionStopped(quint32 fid);
    void slotFunctionGone(quint32 fid);
    /** A function deleted: the buttons and faders on it drive nothing (a
     *  function made later may get its ID) */
    void slotFunctionRemoved(quint32 fid);
    /** A new function has no dimmer (a copy doesn't bring one); one that
     *  takes the place of another (an effect made an FX) keeps the dimmer, and
     *  a super scene gives it to its new tracks and static values */
    void slotFunctionAdded(quint32 fid);
    void slotFunctionChanged(quint32 fid);
    /** The patch changed: the movement speed faders on the fixtures of now */
    void slotFixturesChanged();
    /** (ola 4) A fixture group deleted: the palettes sections on it are on
     *  their own fixtures now, also when a group made later gets its ID */
    void slotGroupRemoved(quint32 id);
    /** What moves changed (a function, the FX of the programmer): the speed
     *  of the movement goes there again */
    void slotMotionChanged();

private:
    struct Node
    {
        QString id;
        QString split;          // "none", "h" or "v"
        qreal ratio = 0.5;
        QVariantMap props;      // sections: type, title... and "items"
        std::unique_ptr<Node> a;
        std::unique_ptr<Node> b;
    };
    struct Page
    {
        /** (barra de pestañas · ola 3) "p" and a number, unique in the show */
        QString id;
        QString name;
        std::unique_ptr<Node> root;
    };

    Node *find(Node *node, const QString &id, Node **parent = nullptr) const;
    Node *findSection(int page, const QString &id, Node **parent = nullptr) const;
    std::unique_ptr<Node> newSection(const QString &type);
    QString nextId(const QString &prefix);
    QVariantMap toMap(const Node *node) const;
    void saveNode(QXmlStreamWriter *doc, const Node *node) const;
    std::unique_ptr<Node> loadNode(QXmlStreamReader &root);
    void loadVersion1Page(QXmlStreamReader &root, Page &page);
    /** "Go to a cue" buttons saved before they kept their cue (by place
     *  only): bound to the cue at that place, as the show was saved */
    void bindGoToCues(Node *node);
    /** A loaded show (a damaged or edited file): a section or a page without
     *  an ID or with the ID of another one gets a new one (a page of a show
     *  of 1.1.2 or before: its first one); the IDs of the functions that
     *  aren't there are let go */
    void checkLoaded();
    /** The buttons and faders (their targets) on the functions $gone says
     *  (by their functionId) drive nothing. @return whether any changed */
    bool forgetFunctions(const std::function<bool(const QVariant &)> &gone);

    /** An item of a buttons, faders or dials section in a section of $type
     *  (not between faders and dials): empty when it can't drive anything there */
    static QVariantMap convertItem(const QVariantMap &item, const QString &type);
    /** $item of a section of $from as it is in one of $to; empty: it can't be */
    static QVariantMap itemFor(const QVariantMap &item, const QString &from, const QString &to);

    /** The group that plays a scene, if any */
    Zone *zoneFor(quint32 functionId) const;
    /** The fixtures a colour wheel or an XY grid acts on */
    QList<quint32> sectionFixtures(const Node *node) const;
    /** The pages changed; $text: what the edit did, for its undo */
    void changed(const QString &text = QString());

    /** The pages and the ones pinned, as they are saved */
    void savePages(QXmlStreamWriter *doc) const;
    QByteArray pagesXml() const;
    struct Edit
    {
        QString text;
        /** The pages on its other side */
        QByteArray pages;
        /** ... and how the controls get to their cells there */
        QList<Moves> moves;
    };
    bool travel(QList<Edit> &from, QList<Edit> &to);

private:
    /** The last pages that settled (null: not known, no edit comes from
     *  them), and the edits before and after them */
    QByteArray m_settled;
    QString m_editText;
    QList<Edit> m_undo, m_redo;
    /** The controls moved since the last edit, back to where they were */
    QList<Moves> m_wayBack;
    void tellMoved(const Moves &moved);
    /** From the last change to an edit */
    QTimer m_settle;

    Doc *m_doc;
    ZoneManager *m_zones;
    std::vector<Page> m_pages;
    /** (barra de pestañas · ola 3) The IDs of the pages fixed on the tab bar,
     *  in the order of their tabs: only pages there are, each once */
    QStringList m_pinned;
    /** The IDs checkLoaded() gave the pages of the show opened */
    QStringList m_madeAtLoad;
    /** The last ID given out (kept in the file: an ID never comes back, not
     *  after a save either) */
    int m_lastId;
    int m_revision;

    /** Scene faders on scenes of no group (a group has the level of its
     *  scenes): the level of each scene that plays, and its overrides */
    QHash<quint32, QList<int>> m_overrides;
    QHash<quint32, qreal> m_levels;
    /** The scenes flash buttons hold pressed: how many buttons each */
    QHash<quint32, int> m_flashPressed;
    /** (w2fix) The Flash of each fader held (by its targets): how many hold
     *  it (the computer and the phone), since the first press */
    struct FaderFlash
    {
        int count = 0;
        QElapsedTimer since;
    };
    QHash<QString, FaderFlash> m_faderFlashes;
    int m_faderFlashMaxMs = kFaderFlashMaxMs;
    /** The key of a fader (its targets) */
    static QString faderFlashKey(const QVariantMap &item);
    void faderFlashPressed(const QVariantMap &item);
    void faderFlashReleased(const QVariantMap &item);
    /** The level of the fader on a scene of no group as its intensity */
    void applySceneLevel(Function *f);
    /** "sceneRun" faders on scenes of no group (a group keeps the speed of
     *  the run, Zone::setRunSpeed): the speed each had before the fader gave
     *  it one, and the one it gave. Given back when it stops, whoever stops
     *  it, unless something else changed its speed meanwhile */
    struct RunSpeed
    {
        qreal before = 1.0;
        qreal given = 1.0;
    };
    QHash<quint32, RunSpeed> m_runSpeeds;
    void restoreRunSpeed(quint32 fid);

    /** The dimmers of the scenes (setSceneDimmer), below 1 only */
    QHash<quint32, qreal> m_sceneDimmers;
    /** Those that went with their last control: an undo brings them back */
    QHash<quint32, qreal> m_droppedDimmers;
    /** A dimmer is the base of the intensity of the function (the levels of
     *  the groups, playbacks and faders are overrides that multiply it); a
     *  super scene has one per track, and its static values */
    void applySceneDimmer(Function *f, qreal dimmer);
    /** No dimmers (another show): the scenes still there back to full */
    void clearSceneDimmers();
    /** The dimmers no "sceneDimmer" fader or dial is on any more go (their
     *  scenes back to full): a dimmer lives with its controls */
    void pruneSceneDimmers();
    /** The scenes no "scene" or "sceneRun" fader or dial is on any more are
     *  let go (they play on): a hold lives with its controls */
    void pruneHolds();
    /** The scenes the faders and dials of every page have as targets of
     *  the $kinds ("sceneDimmer", "scene"…); $shownOnly: only those of
     *  faders and dials drawn (not out of their table, made smaller) */
    QSet<quint32> controlledScenes(const QStringList &kinds, bool shownOnly = false) const;
    /** At the bottom of the travel, a scene or a playback fader stops it */
    static bool bottomStops(const QVariantMap &target);
    /** A "map" target on the fader of a playback that is an A/B crossfade:
     *  its Flash is the flash of the playback */
    bool flashesPlayback(const QVariantMap &target) const;
    /** The scenes the targets of a control start ("scene", "sceneRun") */
    static QList<quint32> startedScenes(const QVariantList &targets);

    void setTargetLevel(const QVariantMap &target, qreal level);
    qreal targetLevel(const QVariantMap &target) const;
    /** The fixtures of a movement speed fader: of its group, or every one
     *  with pan or tilt (-1) */
    QSet<quint32> motionFixtures(int groupId) const;
    /** $f moves pan or tilt of one of $fixtures: an FX of pan/tilt, a Move
     *  FX, steps with positions, a cuelist with an FX of pan/tilt */
    bool movesHeads(Function *f, const QSet<quint32> &fixtures) const;
    /** The speed of the movement of every fader on what moves its heads (the
     *  last fader moved last); the rest at its own speed */
    void applyMotion();

    LiveMixer *m_mixer;
    DtcCore *m_core;
    int m_currentPage;
    /** Movement speed faders: the level of each group, x0.1 to x10 */
    QHash<int, qreal> m_speedLevels;
    /** The fixture groups of the speed faders moved, the last one moved last */
    QList<int> m_speedOrder;

    /** A timer section that was started: running since $start (on the
     *  clock), with $acc ms counted before */
    struct Timer
    {
        bool running = false;
        qint64 start = 0;
        qint64 acc = 0;
    };
    QHash<QString, Timer> m_timers;
    QElapsedTimer m_clock;
    int m_timerRevision;
    /** Whether $sectionId is a timer section of a page */
    bool isTimer(const QString &sectionId) const;
    /** The timers of sections that aren't timers any more (removed, another
     *  type, their page removed) go */
    void pruneTimers();
    /** No timers (another show) */
    void clearTimers();
    void timersEdited();

    /** (barra de pestañas · ola 4) The group chosen in each palettes section
     *  (by section ID, as the timers): live, not saved */
    QHash<QString, int> m_paletteGroups;
    /** Whether $sectionId is a palettes section of a page */
    bool isPalettes(const QString &sectionId) const;
    /** A fixture group of the user: there, and not one of a colour effect */
    bool isUserGroup(int groupId) const;
    /** The choices of sections that aren't palettes sections any more go */
    void prunePaletteGroups();
};

#endif
