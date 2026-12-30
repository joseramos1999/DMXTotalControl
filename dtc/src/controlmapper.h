/*
  DMX Total Control
  controlmapper.h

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

#ifndef CONTROLMAPPER_H
#define CONTROLMAPPER_H

#include <QObject>
#include <QPointer>
#include <QVariant>
#include <QHash>
#include <QList>
#include <QPair>
#include <QSet>
#include <QElapsedTimer>
#include <QUrl>

#include <QModelIndex>

class QXmlStreamReader;
class QXmlStreamWriter;
class QTimer;
class PadLights;
class DtcCore;
class Function;
class Zone;

#define KXMLDTCMappings QStringLiteral("Mappings")
#define KXMLDTCMappingTemplate QStringLiteral("DMXTotalControlMappings")

/**
 * External control through mappings: MIDI, OSC, DMX input and
 * the keyboard drive scenes, groups, masters, the mixer, blackout, tap...
 *
 * Devices are the input lines of the QLC+ plugins: enabling one patches it
 * as the input of a universe, and its MIDI output as the feedback of the same
 * universe (LEDs of controllers like the Akai APC mini).
 *
 * A mapping is a map:
 *   source:   "midi", "osc", "dmx", "key" (keyboard)
 *   device:   the device key ("plugin|line name"), "" for any device
 *   channel:  the QLC+ input channel (MIDI: CC 0-127, notes 128-255, MIDI
 *             channel in the 4 top bits), or key: the OSC path / keyboard key
 *   target:   what it drives (see targets()), with functionId, zoneId,
 *             index, mixerId when it needs them; the playbacks: pbPage (-1
 *             follows the current playback page), slot and cue (0-based), or
 *             a functionId (>= 0) that acts on that function wherever it is
 *             (with cueUid, a go to a cue is bound to that cue of the list).
 *             zoneId -1 is "all groups" (release, next, previous), -2 a
 *             deleted group (nothing); a deleted function leaves functionId
 *             -1 (and slot -1 on the playbacks: nothing); a SHOW fader
 *             (surfaceFader) is found by its section, wherever its page went.
 *             functionId -2 on a scene, its live dimmer or speed is the
 *             selected scene (ZoneManager::selectedScene), whichever it is.
 *             (Barra de pestañas · ola 2) «Ir a una pestaña» (appPage): pageId,
 *             a page of the program (pages()); one this version doesn't know
 *             (a show of a newer one) is kept and does nothing
 *   mode:     buttons "toggle", "flash", "on", "off";
 *             faders "absolute", "incremental", "relative" (encoders, 64 is
 *             still), "relative2c" (encoders, two's complement: 1 up, 127 down)
 *   min, max: range in % (faders; min above max is an inverted range), invert,
 *             step (%), loop
 *   pickup:   an absolute fader without a motor takes over only when it meets
 *             the level of its target (after a page change, or a change from
 *             the screen), so nothing jumps
 *   feedback: send the state back; onValue, offValue, pausedValue (0-127),
 *             and on the scenes fadeValue while they fade in or out (-1: no
 *             colour of its own, the fade in shows on and the fade out off;
 *             on the health pad «Error visto», -1: that of «Error nuevo»).
 *             An absolute fader (a motorised one) is not pushed while the
 *             hand moves it: once it has been still for a moment, it is only
 *             moved when its target ended somewhere else (slotFeedback)
 *   ledFrom:  the LED takes a colour of the SHOW: "button", of the button in
 *             cell ledCell of section ledSection; "slot", of its playback
 *             (none: its own colours; see «The colours of the SHOW»)
 *   shift:    (bancos) it acts while a "shift" target is held, and then the
 *             other mappings of its control don't (absent: false)
 *   bank:     its group and its scene are 8 further on in each bank
 *             ("bankGroups", "bankScenes") (absent: false)
 */
class ControlMapper : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(QVariantList mappings READ mappings NOTIFY mappingsChanged)
    /** Changes with the mappings, without describing them all as mappings
     *  does (the badges of learn mode, on hundreds of controls, count them) */
    Q_PROPERTY(int revision READ revision NOTIFY mappingsChanged)
    /** The last messages in and out: { time, direction, device, text, value } */
    Q_PROPERTY(QVariantList monitor READ monitor NOTIFY monitorChanged)
    /** Learn mode: the mappable controls of the UI can be picked */
    Q_PROPERTY(bool learnMode READ learnMode WRITE setLearnMode NOTIFY learnChanged)
    /** The target waiting for a control to move, or empty */
    Q_PROPERTY(QVariantMap pendingTarget READ pendingTarget NOTIFY learnChanged)
    /** Changes on every input message (activity indicator) */
    Q_PROPERTY(int activity READ activity NOTIFY activityChanged)
    /** The functionId of "the selected scene" (ZoneManager::selectedScene) */
    Q_PROPERTY(int selectedSceneId READ selectedSceneId CONSTANT)
    /** Some mapping drives the selected scene (Live marks it) */
    Q_PROPERTY(bool usesSelectedScene READ usesSelectedScene NOTIFY mappingsChanged)
    /** (Barra de pestañas · ola 2) The id of the page on screen ("live",
     *  "program"…; Main.qml writes it): the LED of «Ir a una pestaña» */
    Q_PROPERTY(QString shownPage READ shownPage WRITE setShownPage NOTIFY shownPageChanged)

public:
    ControlMapper(DtcCore *core, QObject *parent = nullptr);
    ~ControlMapper();

    /*********************************************************************
     * Devices
     *********************************************************************/
    /** [{ key, plugin, name, kind, enabled, feedback, canFeedback, universe,
     *  group, controller }], the lines of the input plugins now; Parte 2 · 4:
     *  with waiting (an enabled device whose port isn't there: a row of its
     *  own, after its plugin's lines), ledsWaiting (its input is there, its
     *  LED output isn't), openFailed (there, its input or its LEDs don't
     *  open; reason "input" or "leds") and alias (the port it uses as its own,
     *  «2- APC mini mk2», or ""; that port has no row of its own). Lists the
     *  lines of every plugin: on demand, never on a timer */
    QVariantList devices() const;
    /** Parte 2 · 4: what each enabled device is doing now, from the patches
     *  only (never a plugin's lines: the health pilot reads it every second,
     *  «Revisar» on demand): [{ key, plugin, name, kind, universe, mappings,
     *  controller, state ("ok", "gone": it waits for its port, "failed": it
     *  is there and doesn't open), reason ("input" or "leds" with "failed"),
     *  waiting, ledsWaiting, openFailed, alias, since (ms since 1970 of its
     *  last change in this session, -1: none), watched (its plugin finds its
     *  ports by itself while the program runs) }] */
    QVariantList deviceStates() const;
    /** Parte 2 · 4: whether the plugin $plugin finds new ports by itself
     *  while the program runs (the MIDI one on Windows, MidiWatcher) */
    bool findsPortsByItself(const QString &plugin) const;
    /** The devices in the order of the page: first the controllers (MIDI,
     *  OSC) and every device enabled (group "controllers"), then the other
     *  DMX inputs, a line for each network card (group "dmx"). The rest of
     *  the order is kept */
    static QVariantList sortDevices(const QVariantList &devices);
    Q_INVOKABLE void setDeviceEnabled(const QString &key, bool enabled);
    Q_INVOKABLE void setDeviceFeedback(const QString &key, bool enabled);
    /** Send the tempo of the show to the MIDI device $key as a MIDI clock
     *  (its feedback on). Saved in the show, with its patch */
    Q_INVOKABLE void setDeviceClock(const QString &key, bool enabled);
    /** The OSC device $key, enabled: $ports is { inputPort, feedbackIP,
     *  feedbackPort }, any of them. Saved in the show */
    Q_INVOKABLE void setOscPorts(const QString &key, const QVariantMap &ports);
    /** «Buscar de nuevo»: the MIDI ports are really looked at again (the
     *  ports there stay open; one there that didn't open is tried again),
     *  then the ports of the MIDI controllers enabled and open are closed
     *  and opened again at their numbers now (a handle that died with its
     *  name still there: after a sleep, a hub that lost power) and get
     *  their mode and all their LEDs again. «Devices searched again» when
     *  nothing changed (else the changes speak). @return whether the ports
     *  changed */
    Q_INVOKABLE bool refreshDevices();
    /** Parte 2 · 4: after a show was read, the controllers its patches found
     *  by their UID on a port whose name changed (InputOutputMap::
     *  takeInputRenames(): the universe takes the new name, its mappings
     *  still named the old one): their mappings go to the new name, said
     *  («The mappings of %1 go to %2»). @return how many controllers (the
     *  show then changed) */
    int adoptRenamedDevices();
    /** Parte 2 · 4 «Usar otro…» (D4): the controller $oldKey (waiting: it
     *  came back with another name; or there, by Bluetooth) becomes $newKey,
     *  a device there with no mappings: its universe (input and LEDs, with their settings) and every
     *  mapping of it go to $newKey; the show is modified; it gets ready.
     *  @return whether it moved */
    Q_INVOKABLE bool reassignDevice(const QString &oldKey, const QString &newKey);
    /** The devices $key («Usar otro…») can move to: of its kind, there, with
     *  no mappings nor used by another one; as devices() gives them. Lists the
     *  lines of the plugins: on demand */
    Q_INVOKABLE QVariantList reassignCandidates(const QString &key) const;

    /** The kind of controller of a device, from its name: "apcmini" (Akai
     *  APC mini), "apcmini2" (APC mini mk2), "apc40mk2" (APC40 mkII),
     *  "smcpad" (SMC-PAD, on its first USB port: PadLights) or "".
     *  The second port of the mk2 (Note mode) and the first APC40 (another
     *  protocol) are not controllers */
    static QString controllerOf(const QString &deviceName);
    /** What a mapping on control $channel of $device ("plugin|name") takes
     *  from its controller, as learning gives it: "controller" (see
     *  controllerOf) and, for a button ($leds), the LEDs of that controller
     *  (an RGB pad green when on, at 100 % on the APC mini mk2 and solid on
     *  the APC40 mkII, and pulsing when paused; a button with one LED 1 on
     *  and 2 blinking). Empty for other devices and sources */
    static QVariantMap controllerDefaults(const QString &source, const QString &device, quint32 channel, bool leds);

    /**
     * Map a whole controller in one go, replacing the mappings of the device.
     *
     * Layout "groups", Akai APC mini and mk2: a column of pads per group (its
     * scenes from the top, green when playing, yellow when ready), the faders
     * on the group masters and the last one on the grand master, the buttons
     * under the pads release the groups, the buttons on the right: blackout,
     * stop all, pause, tap, BeatGO, previous, next and flash.
     *
     * Layout "playbacks", the playbacks 1-8 of the current playback page:
     * - APC mini and mk2: a column per playback, its fader (pickup), from the
     *   bottom GO, Pause/Back, Flash and its first 5 cues (cue 1 on top), the
     *   button under the pads releases it; the last fader is the grand master,
     *   the buttons on the right: previous and next page, GO and Back of the
     *   selected playback, blackout, tap, BeatGO and stop all.
     * - APC40 mkII: a track per playback (fader, activator GO, solo
     *   Pause/Back, record arm Flash, track select, clip stop release), the
     *   clip grid on their first 5 cues (green while it plays, pulsing green
     *   for the next one, dim blue the others), the scene buttons on pages
     *   1-5, the bank buttons on the pages and the groups, Play / Record GO
     *   and Back of the selected playback, the device knobs on playbacks 9-16
     *   and the track knobs on the masters of the first 8 groups.
     * @return the number of mappings made (0: no such layout for that controller)
     */
    Q_INVOKABLE int applyTemplate(const QString &deviceKey, const QString &controller,
                                  const QString &layout = QStringLiteral("groups"));

    /** The mappings of the device, with the colours of their LEDs, into the
     *  file $url: a template of the user, for «Map it all» in any show. What
     *  each one is on goes with its name. @return why not (empty: done) */
    Q_INVOKABLE QString saveTemplate(const QString &deviceKey, const QUrl &url) const;
    /** What the template $url has: { error, name (of its file), count } */
    Q_INVOKABLE QVariantMap templateInfo(const QUrl &url) const;
    /** The mappings of the template $url instead of the ones of the device,
     *  on what has the same names in this show. @return { error (nothing
     *  changed), made, missing (things that aren't here) } */
    Q_INVOKABLE QVariantMap applyTemplateFile(const QString &deviceKey, const QUrl &url);

    /** The SysEx messages that put a controller in the mode its mappings
     *  use: the APC mini mk2 in Session mode (its pads play notes 0-63 on
     *  MIDI channel 1 and the host lights them; in Note or Drum mode they
     *  drive nothing), the APC40 mkII in Ableton mode. Others: none */
    static QList<QByteArray> modeMessages(const QString &controller);

    /** "Get ready" for a known controller (an APC with its input and its
     *  LEDs on), after it was switched off and on or its mode changed: it
     *  goes back to the mode of its mappings (the APC40 mkII too, without
     *  opening its port again), its knob rings get ready, and all its LEDs
     *  are sent again. Any other device: nothing */
    Q_INVOKABLE void refreshController(const QString &deviceKey);

public slots:
    /**
     * Get the known controllers with LEDs ready: the APCs ignore note offs
     * (no MIDISendNoteOff), the APC mini mk2 goes into Session mode, the
     * APC40 mkII into Ableton mode (the QLC+ MIDI template, sent when its
     * output opens again) and its knob rings show a single dot. At the
     * start, after opening a show (it patches the universes again), when
     * the LEDs of a device are switched on and after a template; the LEDs
     * are all sent again.
     */
    void initControllers();
    /** Parte 2 · 4: after a show opened (DtcCore::loadShow): one message, a
     *  line for each MIDI controller enabled that waits for its port (three,
     *  then «and N more»); with «Revisar el montaje al abrir» on, only those
     *  without mappings (its notice lists the others). Nothing when none */
    void tellWaitingDevices();
    /** Parte 2 · 4: the computer is back from sleep: a moment later, its MIDI
     *  controllers opened again and ready again, as «Buscar de nuevo» does
     *  (a handle that died while its name stayed listed), without a word
     *  when nothing changed */
    void afterResume();
    /** Parte 2 · 4: the 3 s look of the MIDI ports opened a port that didn't
     *  open (MidiWatcher::portsRetried()): what changed is said */
    void slotPortsRetried();

public:
    /*********************************************************************
     * Mappings
     *********************************************************************/
    QVariantList mappings() const;
    int revision() const;
    /** Parte 2 · 6: the devices the mappings name ("plugin|name") and how
     *  many mappings each has; those on any device and the keys of the
     *  keyboard have no device to miss (not counted) */
    QHash<QString, int> mappedDevices() const;
    /** Parte 2 · 6: mapping $m (as mappings() gives it) drives nothing any
     *  more: what it moved was deleted (a scene, a group, a cuelist of a
     *  playback, a palette, a fixture group, a fader of the SHOW), or its
     *  tab is no page of this version («Ir a una pestaña») */
    bool drivesNothing(const QVariantMap &m) const;
    /** The ids of the mappings that drive nothing (drivesNothing()), sorted */
    QList<int> deadMappings() const;
    /** The targets that can be mapped: [{ target, kind: "button"|"fader", name, needs }] */
    Q_INVOKABLE QVariantList targets() const;
    /** (Barra de pestañas · ola 2) The pages «Ir a una pestaña» opens: [{ id,
     *  name }], in the order of a new rail (the ids and names of pageTable
     *  in Main.qml: the test appPageWired keeps them equal). $keep, an
     *  id this version doesn't know (a mapping of a newer one), at the end
     *  with «(not in this version)» */
    Q_INVOKABLE QVariantList pages(const QString &keep = QString()) const;
    /** $id is a page of pages() */
    static bool isPage(const QString &id);
    /** (barra de pestañas · ola 3) $target is «Página del SHOW»: a page
     *  ("showPage", showPageId: the ID of the page), the next one or the
     *  previous one ("showPageNext", "showPagePrevious") */
    static bool isShowPageTarget(const QString &target);
    /** (barra de pestañas · ola 3) A show loaded: a mapping «Página del SHOW»
     *  that names a page the show hasn't got, or one of the IDs $made the
     *  load had to give (a show saved by an older version lost them: that ID
     *  meant another page), names no page from now on («página borrada»): a
     *  page made later never takes it over */
    void settleShowPages(const QStringList &made);
    QString shownPage() const;
    void setShownPage(const QString &id);
    /** (Barra de pestañas · ola 2) A dialog or a menu is open in $window (a
     *  modal popup, a menu, a file dialog, also those of the rows of a list
     *  or a Repeater): «Ir a una pestaña» does nothing then (no page changes
     *  behind it). Tooltips, the manual, the guide, the list of the health
     *  pilot and «Revisar» are not dialogs */
    Q_INVOKABLE static bool dialogOpen(QObject *window);
    /** Esc in $window, before it is Stop all: the dialog, the menu or the
     *  drop-down list on top closes (when Esc may close it), or the field
     *  being written goes back to what it said and leaves the keyboard. False
     *  when there was nothing of that: Esc is for the page, or Stop all */
    Q_INVOKABLE bool takeEsc(QObject *window);

    Q_INVOKABLE int addMapping(const QVariantMap &mapping);
    Q_INVOKABLE void updateMapping(int id, const QVariantMap &props);
    Q_INVOKABLE void removeMapping(int id);
    Q_INVOKABLE int duplicateMapping(int id);
    Q_INVOKABLE QVariantMap mapping(int id) const;
    /** Human readable source and target of a mapping */
    Q_INVOKABLE QString describeSource(const QVariantMap &mapping) const;
    Q_INVOKABLE QString describeTarget(const QVariantMap &mapping) const;
    /** The mappings driving a target (badges in learn mode) */
    Q_INVOKABLE int countFor(const QVariantMap &target) const;
    /** Whether a target is a button (else a fader) */
    Q_INVOKABLE bool isButton(const QString &target) const;

    /** The functionId a mapping gets to drive the selected scene (-2) */
    int selectedSceneId() const;
    bool usesSelectedScene() const;

    /** Drive a target directly, without a mapping (the SHOW): a button
     *  target is pressed or released (its "mode" as in a mapping: toggle
     *  by default), a fader target gets a level 0..1 */
    Q_INVOKABLE void pressTarget(const QVariantMap &target, bool pressed);
    /** What a button target plays stops, whatever the mode of the buttons
     *  (a right click on a SHOW button): a scene (not one a fader of the
     *  SHOW holds up), a group, a playback, a palette. The others: nothing */
    Q_INVOKABLE void stopTarget(const QVariantMap &target);
    Q_INVOKABLE void setTargetLevel(const QVariantMap &target, qreal level);
    /** -1: nothing there, 0 off, 1 on, 2 paused */
    Q_INVOKABLE int targetState(const QVariantMap &target) const;
    /** The scenes flash mappings hold pressed now: Stop all doesn't keep
     *  them to bring them back */
    QSet<quint32> flashScenes() const;
    /** Parte 2 · 2 (w2fix): the keys of the mixers (full, strobe,
     *  fullExclusive, blackout) a mapping in its «flash» mode holds now
     *  ({ mixer ID, key }): the live snapshot writes them off */
    QSet<QPair<int, QString>> heldMixerKeys() const;
    Q_INVOKABLE qreal targetLevel(const QVariantMap &target) const;
    /** The cue index a "go to a cue" target plays: by "cueUid" when it has
     *  one (a SHOW button on a cue of a cuelist: cues recorded, deleted or
     *  renumbered before it don't move it to another cue; -1 once that cue
     *  is deleted), else "cue" (positional, the cue grid of the APCs) */
    Q_INVOKABLE int cueIndexOf(const QVariantMap &target) const;

    /** Playback pages moved or one was deleted (PlaybackManager::pagesRenumbered):
     *  a target bound to a slot of a page (pbPage >= 0) follows its page; when
     *  the page is deleted, a GO, Back, Pause/Back, Release, go to a cue or
     *  Flash drives the function that was there (it keeps playing), anything
     *  else is bound to nothing (slot -1). Page targets ("page 2", the APC
     *  scene buttons) stay where they are. @return whether $target changed */
    static bool followPlaybackPages(QVariantMap &target, const QList<int> &newIndexes,
                                    const QHash<int, quint32> &removedSlots);

    /** The range of a fader ("min", "max": 0-100 %, "invert") as 0..1, the
     *  whole range when they are missing. From above To is an inverted range,
     *  as with Invert. The faders of the SHOW have one too */
    static void rangeOf(const QVariantMap &m, qreal &min, qreal &max, bool &invert);

    /** An RGB pad: a note on MIDI channel 1, the pads 0-63 of the APC mini
     *  mk2 or the clip grid (0-39) and scene buttons (82-86) of the APC40
     *  mkII. Its LED takes a colour (the velocity) and a way to light (the
     *  MIDI channel of the state) */
    Q_INVOKABLE static bool isRgbPad(const QVariantMap &m);
    /** The MIDI channel (1-based) of a state of the LED of a button ("on",
     *  "off", "paused", "fade") when the mapping has none of its own (its
     *  "<state>Channel" is 0). 0: the channel of the control. The RGB pads of
     *  the APC mini mk2 light "on" full (7), "off" and "paused" dim (1) and
     *  "fade" pulsing (10); those of the APC40 mkII are solid (0), "fade"
     *  pulsing (10). (Parte 2 · 5, w5pad) The health pad lights as one
     *  learnt from the pilot: "on" («Error nuevo») blinking (14) on both,
     *  "fade" («Error visto», the calm state) solid, as any "on" */
    Q_INVOKABLE static int defaultLedChannel(const QVariantMap &mapping, const QString &state);
    /** (Parte 2 · 5, w5pad) The value (the colour) a state of the LED of a
     *  button lights with: its "<state>Value"; «Error visto» of the health
     *  pad without one of its own (fadeValue -1) has that of «Error nuevo» */
    Q_INVOKABLE static int ledValue(const QVariantMap &mapping, const QString &state);
    /** (Parte 2 · 5) The LED of $target has a fourth state ("fade"): the
     *  fades of a scene (when it has a colour of its own for them) and «Error
     *  visto» of the health pad ("health", always with its colour) */
    Q_INVOKABLE static bool hasFourthState(const QString &target);
    /** (Parte 2 · 5) The LED states of $target for the editor: [{ key ("on",
     *  "off", "paused", "fade"), name, optional (a scene's fade: switched on
     *  or not) }]. The health pad: «Error nuevo», «Todo bien», «Aviso»,
     *  «Error visto» */
    Q_INVOKABLE QVariantList ledStates(const QString &target) const;
    /** The messages that show what feedbackOf() gives ($value on $channel,
     *  $stateChannel) on the device: [(QLC+ channel, value)]. One, except on
     *  an RGB pad of the APC40 mkII, where MIDI channel 1 sets the colour and
     *  the others a second colour it pulses or blinks to: pulsing or blinking
     *  is dark on channel 1, then the colour on its channel; a solid colour
     *  goes first on every other channel the mapping lights with (and on
     *  $previous, the one it pulsed or blinked with last), then on channel 1,
     *  so an earlier pulse or blink stops */
    static QList<QPair<quint32, int>> ledMessages(const QVariantMap &m, int value, quint32 channel,
                                                  int stateChannel, int previous = 0);
    /** What the feedback of mapping $m sends now (also used by the tests):
     *  $value 0-255 on the QLC+ $channel (the MIDI channel of the state of
     *  an LED in its top bits), $stateChannel that MIDI channel (1-based,
     *  0: the one of the control). A scene that fades in or out shows
     *  "fade" when the mapping has a fadeValue (paused and waiting win) */
    void feedbackOf(const QVariantMap &stored, int &value, quint32 &channel, int &stateChannel) const;
    /** The messages the LED of mapping $m gets when its state changes (also
     *  used by the tests): feedbackOf() through ledMessages(), after the way
     *  it pulsed or blinked last */
    QList<QPair<quint32, int>> feedbackMessages(const QVariantMap &m) const;

    /*********************************************************************
     * The colours of the SHOW on the pads
     *
     * A pad learnt from a button of the SHOW (ledFrom "button", ledSection,
     * ledCell: where that button is) or from a button of a playback
     * (ledFrom "slot": its pbPage and slot) takes its colour: the colour is
     * written in its LED keys (onValue, pausedValue, offValue dim, fadeValue
     * when it has one; LedColours), so a show opened in an older version
     * lights the same. It follows the button: a new colour, the button
     * moved in its section (or elsewhere, when every button on what it
     * drives has one colour); a button not found leaves the colours it had
     * (its link stays). The pads of the safety and of the health pilot keep
     * their own colours
     *********************************************************************/
    /** A pad whose LED takes colours: an RGB pad (isRgbPad) or a pad of the
     *  first APC mini (notes 0-63 on MIDI channel 1: green, red, yellow) */
    Q_INVOKABLE static bool colourPad(const QVariantMap &m);
    /** The colour the LED of mapping $m shows when on ("#rrggbb"), "" for
     *  a control without colours or dark (the chip of the list) */
    static QString ledRgb(const QVariantMap &m);
    /** The link of the LED of mapping $id, for the editor: { from ("",
     *  "button", "slot"), canLink (a colour pad on a target a button of the
     *  SHOW can have, not of the safety), safety (it keeps its own colours),
     *  colour (the colour it takes now, "" none), broken (its button or its
     *  playback isn't found: it keeps the colours it had), label (of that
     *  button, or the name of the playback), pageName, noColour (the first
     *  APC mini, a colour it doesn't have: it keeps its own), dimOff (off,
     *  its colour dim; else dark), hasDim (it has a dim colour: not the
     *  first APC mini) } */
    Q_INVOKABLE QVariantMap ledLink(int id) const;
    /** «Buscar en el SHOW»: the buttons of the SHOW that drive what mapping
     *  $id drives: [{ page, pageName, section, sectionTitle, cell, label,
     *  colour }] */
    Q_INVOKABLE QVariantList linkCandidates(int id) const;
    /** The LED of mapping $id takes the colour of the button of the SHOW in
     *  cell $cell of section $section, from now on. @return whether (that
     *  button drives what it drives) */
    Q_INVOKABLE bool linkLeds(int id, const QString &section, int cell);
    /** The LED of mapping $id keeps the colours it shows now, as its own */
    Q_INVOKABLE void unlinkLeds(int id);
    /** Off, a linked LED: its colour dim ($dim) or dark («Apagado») */
    Q_INVOKABLE void setLedOffDim(int id, bool dim);
    /** «Tomar los colores del SHOW»: the colour pads of $deviceKey not
     *  linked yet take the colour of the button of the SHOW that drives what
     *  they drive (when all of those have one colour); a GO, Back, Flash...
     *  of a playback that no button has, the colour of the playback.
     *  @return { linked, ambiguous (buttons of different colours), none
     *  (nothing to take it from), already (linked before), noColour (linked
     *  to a colour the controller hasn't: they keep their own until it has) } */
    Q_INVOKABLE QVariantMap takeShowColours(const QString &deviceKey);

    /** Forget every mapping (their LEDs go off) */
    void clear();

    /** Turn off the LEDs of every button mapping, e.g. when the
     *  application closes: the controller doesn't stay lit */
    void lightsOff(const QString &onlyDevice = QString());
    /** No more feedback to the controllers (the application closes: their
     *  LEDs go off after, nothing else is sent to them) */
    void stopFeedback();

    /*********************************************************************
     * Learn
     *********************************************************************/
    bool learnMode() const;
    void setLearnMode(bool enable);
    QVariantMap pendingTarget() const;

    /** The next control that moves drives $target (a new mapping) */
    Q_INVOKABLE void startLearn(const QVariantMap &target);
    /** The next control that moves becomes the source of mapping $id */
    Q_INVOKABLE void learnSource(int id);
    Q_INVOKABLE void cancelLearn();
    /** What is being learnt follows the $band of the music (MusicLevels):
     *  the music always moves, so it is chosen, not moved */
    Q_INVOKABLE void learnMusic(int band);

    /*********************************************************************
     * Input
     *********************************************************************/
    /** A keyboard key from the UI. @return true when a mapping used it */
    Q_INVOKABLE bool keyEvent(const QString &key, bool pressed);

    /** The keyboard of the whole app: install it on the application. Mapped
     *  keys (and any key while learning) don't reach the shortcuts. Keys go
     *  to text fields as usual, and Ctrl/Alt and Esc are never used */
    bool eventFilter(QObject *obj, QEvent *event) override;
    /** The name of a key for the mappings: "Q", "1", "Space", "F10" */
    static QString keyName(int key);
    /** A mapping on the Pause key (learnt before it was the show stop's):
     *  while the show has one, Pause drives it and not the show stop */
    static bool onPauseKey(const QVariantMap &m);

    /** An input message (also used by the tests) */
    void handleInput(const QString &source, const QString &device, quint32 channel,
                     const QString &key, uchar value);

    /** The last messages in and out, newest first: { time, direction, device,
     *  text, value, serial } (serial: a number that grows with each message) */
    QVariantList monitor() const;
    Q_INVOKABLE void clearMonitor();
    int activity() const;

    /** Describe a QLC+ MIDI input channel: "CC 7 · ch 1", "Note 60 · ch 10" */
    static QString describeMidi(quint32 channel);

    /** The device enabled as the input of $universe ("plugin|line"), empty
     *  when it has none; $kind: "midi", "osc" or "dmx" */
    QString deviceKeyOf(quint32 universe, QString *kind = nullptr) const;
    /** The universe whose input is the device $deviceKey, -1: not enabled */
    int universeOf(const QString &deviceKey) const;

    /*********************************************************************
     * Load & Save
     *********************************************************************/
    /** $add: to the mappings there are (those of another show: ShowParts),
     *  but on a control that has one already */
    bool loadXML(QXmlStreamReader &root, bool add = false);
    bool saveXML(QXmlStreamWriter *doc) const;

signals:
    void devicesChanged();
    void mappingsChanged();
    void monitorChanged();
    void learnChanged();
    void activityChanged();
    /** A mapping was learnt (for a message in the UI) */
    void learnt(const QString &description);
    /** (Barra de pestañas · ola 2) A control (a pad, a key, OSC, DMX) asks
     *  for the page $pageId («Ir a una pestaña», a page of pages()): Main.qml
     *  goes there, or not (the kiosk, a dialog open; a locked screen: a
     *  notice, never the password). Never from the SHOW, the phone or a cue */
    void pageWanted(const QString &pageId);
    /** (Barra de pestañas · ola 3) A control asks for the page $pageId of
     *  the SHOW («Página del SHOW»: that one, the next or the previous one;
     *  a page there is): Main.qml shows it, also in the kiosk, or not (a
     *  dialog open). Never from the SHOW, the phone or a cue */
    void showPageWanted(const QString &pageId);
    void shownPageChanged();
    /** Something to tell the user (a show opened with mappings on Pause: an
     *  error; Parte 2 · 4: the controllers a show opened without, the
     *  mappings moved to another device, «Devices searched again»: not) */
    void message(const QString &text, bool isError = true);
    /** Parte 2 · 4: a controller enabled changed ($key "plugin|name", $name
     *  as Mapeos shows it): $state "gone" (unplugged: what it held was let
     *  go, $released buttons), "back" (plugged in again: its mode and its
     *  LEDs sent), "alias" (back under another name Windows gave it, used as
     *  its own), "busy" (there and it doesn't open: another program may hold
     *  it; told once). $text: the message to show, in the language of the
     *  program (an error for "gone" and "busy"). The toasts of one device
     *  replace each other (key: the device) */
    void controllerChanged(const QString &name, const QString &state, int released,
                           const QString &key, const QString &text);
    /** Parte 2 · 4 (D3): a MIDI device plugged in that the show doesn't use
     *  and may want: a known controller, or one its mappings name. Never a
     *  port a controller that waits takes as its own («2- APC mini mk2») */
    void newController(const QString &key, const QString &name);

private slots:
    void slotInputValueChanged(quint32 universe, quint32 channel, uchar value, const QString &key);
    /** A SysEx from the input of $universe: what an SMC-PAD answers */
    void slotSysEx(quint32 universe, quint32 input, const QByteArray &message);
    /** A universe added or removed: the devices */
    void slotUniversesChanged();
    /** Every tick: what changed goes back to the devices (the LEDs, the
     *  motorised faders that are not being moved) */
    void slotFeedback();
    void slotFieldEdited();
    /** The music moved: the mappings that follow it */
    void slotMusicMoved();
    void slotPlaybackPagesRenumbered(const QList<int> &newIndexes, const QHash<int, quint32> &removedSlots);
    /** The LEDs of the device of a universe that goes are turned off first */
    void slotUniverseAboutToBeRemoved(int universe);
    /** The mappings of a deleted function or group drive nothing */
    void slotFunctionRemoved(quint32 functionId);
    void slotFixtureGroupRemoved(quint32 groupId);
    void slotZonesAboutToBeRemoved(const QModelIndex &parent, int first, int last);
    /** The SHOW faders mapped follow their pages */
    void slotSurfacePagesChanged();
    /** The controls of the SHOW went from a { section, cell } to another: the
     *  mappings of its faders go with them */
    void slotCellsMoved(const QHash<QPair<QString, int>, QPair<QString, int>> &moved);
    /** Parte 2 · 4: the lines of plugin $plugin changed (its patches found
     *  their lines again): for a MIDI plugin, the controllers that went, came
     *  back, don't open, took another name; the new ports worth offering */
    void slotPluginConfigurationChanged(const QString &plugin);
    /** What the mappings drive was renamed (a scene, group, palette...):
     *  their descriptions (targetText) are read again, once for a burst */
    void slotNamesChanged();
    /** New groups: their names are followed too */
    void slotZonesChanged();
    /** A cue with actions started (MasterTimer::cueActions): they are done,
     *  as presses of their targets. The same cue again within 200 ms does
     *  nothing, and a list an action started doesn't start, with its
     *  actions, a list earlier in that chain (cuelists that start each
     *  other). Releasing all the playbacks or a group leaves the list itself */
    void slotCueActions(quint32 functionId, quint32 cueUid);

private:
    /** A device of devices() that initControllers() gets ready: a known
     *  controller (an APC) on MIDI, enabled, with its LEDs on */
    static bool isReadyController(const QVariantMap &device);
    /** The colours of the SMC-PAD $key, made and started the first time */
    PadLights *padLights(const QString &key);
    /** Get the controller $device ready (initControllers()). $again
     *  ("Get ready"): the APC40 mkII gets its mode again even when its port
     *  stays open */
    void readyController(const QVariantMap &device, bool again);
    void log(const QString &direction, const QString &device, const QString &text, int value);
    /** Forget the control being learnt, if any (its mapping or its show went) */
    void dropPendingLearn();
    /** The page of the SHOW fader of a "surfaceFader" mapping (-1: gone) and the fader */
    int surfacePageOf(const QVariantMap &m) const;
    QVariantMap surfaceFaderItem(const QVariantMap &m) const;

    /** Apply a message to a mapping */
    void apply(const QVariantMap &stored, uchar value);
    /** (bancos) A "shift" target is held */
    bool shiftHeld() const;
    /** Shift pressed or let go of: the controls with a mapping for each case
     *  change their LEDs, and their faders meet their target again */
    void settleShift();
    /** The bank shown now, from 0, and how many there are: of the groups, or
     *  of the scenes of the group with the most */
    int bankNow(bool groups) const;
    int bankCount(bool groups) const;
    /** The next one, after the last the first: said on screen */
    void nextBank(bool groups);
    /** $m on its group and its scene in the banks shown now */
    QVariantMap banked(const QVariantMap &m) const;
    /** $select: a scene it starts becomes the selected scene (a press);
     *  false for the actions of the cues (nobody pressed it) */
    void applyButton(const QVariantMap &m, bool pressed, bool select = true);
    /** pressTarget(), and whether a scene it starts is selected */
    void applyTarget(const QVariantMap &target, bool pressed, bool select);
    void applyFader(const QVariantMap &m, qreal value);
    /** The current value of a fader target, 0..1 */
    qreal faderValue(const QVariantMap &m) const;
    /** The playback a Live Time target drives (its slot, or the selected
     *  one): false when none is selected */
    bool liveTimeSlot(const QVariantMap &m, int *page, int *slot) const;
    /** The feedback state of a button target: 0 off, 1 on, 2 paused */
    int buttonState(const QVariantMap &m) const;
    /** The same for the playback targets (-1 dark: an empty slot, no such cue or page) */
    int playbackState(const QVariantMap &m) const;
    /** What the LED of a button shows: buttonState(), or 3 while a scene
     *  fades in or out, for a mapping with a colour of its own for it. The
     *  health pad's 3 («Error visto»): always on an RGB pad, elsewhere only
     *  with a colour of its own (else 1) */
    int ledState(const QVariantMap &m) const;
    /** The targets on a scene, whose LED can show its fades */
    static bool isFadeTarget(const QString &target);
    /** A function that runs and is still in its fade in (a cuelist: in the
     *  fades of its cue) */
    bool fadingIn(const Function *f) const;
    /** How long a function that stops fades out, in ms (0: none) */
    qint64 fadeOutMs(const Function *f) const;
    /** A fade time of $f in ms (in beats when $f reads its fades in beats),
     *  with the times of its attributes */
    qint64 fadeTimeMs(const Function *f, uint fade, bool out) const;
    /** The scenes the LEDs show the fades of: when each one stops, the
     *  time its fade out ends (on every feedback tick, before the LEDs) */
    void trackFades();
    void applyPlaybackButton(const QVariantMap &m, bool pressed);
    quint32 functionOf(const QVariantMap &m) const;
    Zone *zoneOwning(quint32 functionId) const;
    /** A scene of no group a fader of the SHOW holds up: only the fader stops it */
    bool heldByFader(quint32 functionId) const;
    /** Release a group (-1: every one), all it plays but $except */
    void releaseGroups(int zoneId, quint32 except);
    QVariantMap defaultsFor(const QString &target) const;

    /** Whether the motorised fader of mapping $id gets no feedback $value
     *  now: the hand moved it less than MOTOR_HOLD_MS ago, or it left it
     *  where its target is (then it is done with) */
    bool motorStays(int id, int value, qint64 now);
    /** The feedback of $m, sent when it changed (the body of a tick; $now
     *  m_clock ms; $devices read once, when something is sent) */
    void sendFeedback(const QVariantMap &m, qint64 now, QList<QVariantMap> &devices, bool &devicesRead);

    /** Send a feedback value of a mapping to its device(s), or only to
     *  $onlyDevice ($enabled: enabledDevices(), read once for many messages) */
    void sendToDevices(const QVariantMap &m, quint32 channel, int value, const QString &onlyDevice = QString(),
                       const QList<QVariantMap> *enabled = nullptr);
    /** Turn off the LED of a button mapping (motorised faders stay where they are) */
    void lightOff(const QVariantMap &m, const QString &onlyDevice = QString());
    /** Before a template: the mappings of the device go, their LEDs off first
     *  (the new ones may leave some controls free) */
    void clearDevice(const QString &deviceKey);

    /** A button of the SHOW a LED can take its colour from: where it is, its
     *  colour, its item and the target of the mappings it is; $hidden, in a
     *  cell its table no longer shows */
    struct LedButton
    {
        int page;
        QString pageName;
        QString section;
        int cell;
        QString colour;
        QVariantMap item;
        QVariantMap target;
        bool hidden;
    };
    /** The buttons of the SHOW that do something a mapping can (the hidden
     *  ones too: a LED linked to one keeps it; nothing new links to them) */
    QList<LedButton> ledButtons() const;
    /** Which of $buttons the LED of $m takes its colour from: the one at
     *  its place when it still drives what $m drives (hidden too), else the
     *  first of its section that does (it moved), else the first anywhere
     *  when they all have one colour (those two never hidden). -1: none */
    static int findLedButton(const QVariantMap &m, const QList<LedButton> &buttons);
    /** Whether the LED of $m can be linked: a colour pad, on a button target
     *  (a playback's for "slot"), not of the safety nor the health pilot */
    bool canLinkLeds(const QVariantMap &m, const QString &from) const;
    /** The colour a linked $m takes now: of its button, of its playback; ""
     *  none (broken, an empty slot) */
    QString linkColour(const QVariantMap &m, const QList<LedButton> *buttons = nullptr) const;
    /** $m, linked, after a change: one that can't be any more loses its link
     *  (its colours stay); else it takes the colour of its link, all of it
     *  ($fresh: a new link or a new control), or as a later change (its off
     *  stays dark when it was). @return whether it changed */
    bool settleLink(QVariantMap &m, bool fresh, const QList<LedButton> *buttons = nullptr) const;
    /** The LEDs linked to a button of the SHOW (or, $playbacks, to a
     *  playback) take its colour now. @return whether a mapping changed */
    bool syncLinkedLeds(bool playbacks);

    /*********************************************************************
     * Parte 2 · 4: controllers that come and go
     *********************************************************************/
    /** The enabled devices, from the patches only (no plugin's lines), one
     *  per key (its first universe): { key, plugin, name, kind, enabled,
     *  universe, feedback, controller, waiting, ledsWaiting, openFailed,
     *  reason, alias } */
    QList<QVariantMap> enabledDevices() const;
    /** "ok", "gone", "ledsWaiting", "failed" of a device of enabledDevices() */
    static QString statusOf(const QVariantMap &device);
    /** What the enabled devices are now, without telling anything (the
     *  start, a show opened, a device enabled) */
    void rebuildPresence();
    /** The devices with «Send the tempo» on, to TempoSource */
    void updateClockOut();
    /** A device of enabledDevices() whose state may have changed: told */
    void transition(const QVariantMap &device, const QString &alias);
    /** The buttons of $key (and of any device of its kind) held now are let
     *  go of. @return how many */
    int releaseHeld(const QString &key);
    /** What the music holds down with mapping $id is let go of */
    void releaseMusic(int id);
    /** Its LEDs are all sent again on the next tick (and those of the
     *  mappings on any device of its kind) */
    void resendLeds(const QString &key);
    /** Its faders with pickup (and those on any device of its kind) meet
     *  their target again */
    void resetPickup(const QString &key);
    /** D4 «la reconoce sola»: a controller of $plugin that waits, whose port
     *  came under the name Windows gives a second one («2- APC mini mk2»),
     *  the only one of that name, used by no one: it takes that port as its
     *  own (its name kept, its mappings untouched). @return key -> alias */
    QHash<QString, QString> lookForAliases(const QString &plugin);
    /** A port of $plugin named $port that a controller that waits could take
     *  as its own, or takes */
    bool isAliasPort(const QString &plugin, const QString &port, const QList<QVariantMap> &devices) const;
    /** The input and LED ports of the device $device (of enabledDevices(),
     *  there and open) closed and opened again by their patches, their
     *  settings given again: a handle that died with its name still there.
     *  Only for a plugin that keeps its ports open when it looks again (the
     *  others close and open them at each look) */
    void reopenPorts(const QVariantMap &device);
    /** The device $device (of enabledDevices()) ready again, as one that
     *  comes back: its mode (a known controller), all its LEDs on the next
     *  tick and once more m_ledResendMs later */
    void readyAgain(const QVariantMap &device);
    /** «Buscar de nuevo» ($tell: «Devices searched again» when nothing
     *  changed), and back from sleep: the MIDI ports looked at first (their
     *  numbers fresh), then the MIDI controllers that were and are still
     *  there and open closed and opened again and ready again (a handle
     *  that died with its name still listed: their mode and their LEDs
     *  too); one that doesn't open again is said. @return whether the ports
     *  changed */
    bool lookAgain(bool tell);

private:
    DtcCore *m_core;
    QList<QVariantMap> m_mappings;
    int m_lastId;

    bool m_learnMode;
    QVariantMap m_pendingTarget;
    int m_learnSourceOf;

    QList<QVariantMap> m_monitor;
    /** Numbers the messages of the monitor ("serial"): the list adds the new ones only */
    int m_monitorSerial;
    int m_activity;

    QTimer *m_feedbackTimer;
    /** Last value sent back, by mapping ID */
    QHash<int, int> m_sentFeedback;
    /** The RGB pads of the APC40 mkII that pulse or blink: the MIDI channel
     *  of that way, by mapping ID (a solid colour is sent there too, so it
     *  stops even after the mapping changed) */
    QHash<int, int> m_animatedLed;
    /** (the colours of the SHOW) the LEDs linked while their link had no
     *  colour (learnt on an empty playback): when it has one they take it
     *  whole, their off dim too, as a new link. By mapping ID; not saved */
    QSet<int> m_unpainted;
    /** The fades the LEDs show (trackFades): whether each scene watched was
     *  on at the last tick, and when the fade out of a scene stopped ends
     *  (m_clock ms), by function ID */
    QElapsedTimer m_clock;
    QHash<quint32, bool> m_sceneOn;
    QHash<quint32, qint64> m_fadeOutUntil;
    /** Last state of the buttons (edges), by mapping ID */
    QHash<int, bool> m_pressed;
    /** The last value of the music each mapping got */
    QHash<int, int> m_music;
    /** (bancos) Shift, as the LEDs show it, and the controls (controlOf)
     *  with a mapping for it; the banks shown now (not saved) */
    bool m_shift = false;
    QSet<QString> m_shifted;
    int m_groupBank = 0;
    int m_sceneBank = 0;
    /** What each button held in a bank pressed, by mapping ID: its release
     *  is for that, even in another bank */
    QHash<int, QVariantMap> m_heldAs;
    /** A flash on the selected scene: the scene its press played, which
     *  its release stops (another one may be selected meanwhile), by
     *  mapping ID (0: pressTarget) */
    QHash<int, quint32> m_flashScene;
    /** The scenes flash mappings hold pressed: how many presses each */
    QHash<quint32, int> m_flashPressed;
    /** (w2fix) The keys of the mixers flash mappings hold: how many presses */
    QHash<QPair<int, QString>, int> m_mixerFlashes;
    /** Pickup, by mapping ID: the last level a fader gave its target (only
     *  while the fader is still there), and where the fader was (even when
     *  it didn't drive it) */
    QHash<int, qreal> m_applied;
    QHash<int, qreal> m_physical;
    /** The motorised faders the hand moves: when each one last moved
     *  (m_clock ms) and where to (its feedback value, 0-255), by mapping ID.
     *  Their motor waits until they are still (slotFeedback) */
    struct Touch
    {
        qint64 at;
        int value;
    };
    QHash<int, Touch> m_touch;
    /** Whether each target is a button (isButton runs for every mapping on every feedback tick) */
    mutable QHash<QString, bool> m_buttonKinds;
    /** The name of each target (describeTarget, for every mapping), in the
     *  language of the interface */
    mutable QHash<QString, QString> m_targetNames;
    /** slotNamesChanged() already told the list to read the mappings again */
    bool m_namesPending;
    /** (Barra de pestañas · ola 2) shownPage */
    QString m_shownPage;
    /** Counts the changes of the mappings (revision) */
    int m_revision;
    /** When the actions of each cue (cuelist, cue uid) last ran, on m_actionClock */
    QHash<QPair<quint32, quint32>, qint64> m_actionsRun;
    /** The lists whose actions led to the last GO an action gave each list,
     *  and when (on m_actionClock) */
    QHash<quint32, QPair<QSet<quint32>, qint64>> m_actionChain;
    QElapsedTimer m_actionClock;
    /** The field that has the keyboard, what it said when it took it, or at
     *  its last Enter, and what was typed in it since (takeEsc) */
    QPointer<QObject> m_field;
    QString m_fieldText;
    QString m_fieldTyped;
    void keepFieldText(QObject *field);
    /** The mapped keys held down now (lower case) */
    QSet<QString> m_keysDown;
    /** The window lost the keyboard: the keys held down are let go of
     *  (their release won't come) */
    void releaseHeldKeys();
    /** The show maps Pause (onPauseKey): it keeps the key */
    bool pauseMapped() const;
    /** The mappings on Pause, said once (a show opened with them) */
    void tellPauseKey();

    /** Parte 2 · 4: what each enabled device was at the last look (statusOf())
     *  and since when (ms since 1970, -1 unknown), and the port of another
     *  name it used as its own (its alias, "" its own port): only a change
     *  is told */
    struct Presence
    {
        QString status;
        qint64 since = -1;
        QString alias;
    };
    QHash<QString, Presence> m_presence;
    /** The colours of each SMC-PAD that takes them now, by its device */
    QHash<QString, PadLights *> m_padLights;
    /** The devices whose input went (their messages, maybe queued before,
     *  are dropped until they are back) */
    QSet<QString> m_gone;
    /** The input ports of each MIDI plugin at the last look (new ones are
     *  offered: newController) */
    QHash<QString, QStringList> m_midiInputs;
    /** The second LED resend after a controller came back (ms) */
    int m_ledResendMs;
    /** After the computer is back from sleep, the wait before its MIDI
     *  controllers are opened again (ms) */
    int m_resumeLookMs;

public:
    /** Tests: the second LED resend after a controller came back (1000 ms) */
    void setLedResendMsForTests(int ms);
    /** Tests: the wait after the computer is back from sleep (2500 ms) */
    void setResumeLookMsForTests(int ms);
};

#endif
