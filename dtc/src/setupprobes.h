/*
  DMX Total Control
  setupprobes.h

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

#ifndef SETUPPROBES_H
#define SETUPPROBES_H

#include <QCoreApplication>
#include <QDateTime>
#include <QObject>
#include <QHash>
#include <QSet>
#include <QStringList>
#include <QVariant>

#include "networkwatcher.h"

class ControlMapper;
class InputOutputMap;
class PatchManager;
class ZoneManager;
class DtcCore;
class Doc;

/** Where a problem is fixed: what window.showProblem() (Main.qml) opens */
struct SetupTarget
{
    /** "outputs", "mappings", "patch", "aim", "scenes", "live", "fixtures",
     *  "files", "gdtf"; empty: nowhere (the detail is the advice) */
    QString page;
    /** In that page: "universes", "devices", "plan", "list" */
    QString view;
    /** Fixtures (their ids) */
    QList<quint32> ids;
    /** Universes, 0-based (the engine's index) */
    QList<int> universes;
    /** A device of the mappings ("plugin|name") */
    QString device;
    int functionId = -1;
    int mappingId = -1;
    /** A fixture type */
    QString manufacturer;
    QString model;

    /** { page, view, ids, universes, device, functionId, mappingId,
     *  manufacturer, model } */
    QVariantMap toMap() const;
};

/** Something a problem offers to do. "show": go where it is fixed (its
 *  target; always the first one when there is a target); "useAddress":
 *  move the outputs of an address to another one (value { from, to },
 *  IOManager::useNetworkAddress); "chooseAddress": the same, to one of the
 *  addresses offered (value { from, addresses: [...] }, at most 6, the
 *  likeliest first: never one used by itself); "enable": enable a device
 *  (value: its key, ControlMapper::setDeviceEnabled) */
struct SetupAction
{
    QString id;
    /** Its button, in the language of the program */
    QString text;
    QVariant value;

    /** { id, text, value } */
    QVariantMap toMap() const;
};

/**
 * One problem of the setup of a show on this computer, for «Revisar» (the
 * setup check) and the health pilot: they share its key, its texts and its
 * target.
 *
 * - key: "<kind>:<subject>" (SetupProbes::*Key()), the same problem has the
 *   same key on every run (it is what «Ocultar por ahora» and «Está bien
 *   así» keep);
 * - kind: the part before ':' ("output.waiting");
 * - severity: grave (red: what fails a show), warning (amber), info;
 * - environment: it depends on this computer and what is plugged in (never
 *   «Está bien así»);
 * - area: "outputs", "network", "controllers", "fixtures", "files", "plan",
 *   "follow", "channels", "names", "mappings", "gdtf";
 * - title (one line), detail (a sentence or two): for the screen of this
 *   computer, in its language: they may name a line, a device, a local
 *   address;
 * - publicText: for what can leave the computer (the bug report, the
 *   history of the pilot): English, short, never a path, a user or
 *   computer name, an address, a serial number or a device's own name
 *   (only the kind of output or the model of a known controller);
 * - count: how many things it concerns (the fixtures of its universes, the
 *   mappings of a controller: SetupProbes says for each kind);
 * - ignorable: «Está bien así» can mark it (content problems only).
 */
struct SetupProblem
{
    enum Severity
    {
        Grave,
        Warning,
        Info
    };

    QString key;
    QString kind;
    Severity severity = Warning;
    bool environment = false;
    QString area;
    QString title;
    QString detail;
    /** (w6fix) The detail once marked «Está bien así», when the detail says
     *  to mark it so (empty: the detail) */
    QString fineDetail;
    QString publicText;
    int count = 0;
    SetupTarget target;
    QList<SetupAction> actions;
    bool ignorable = false;
    /** (an output) All its universes still go out through another one */
    bool stillSent = false;

    /** "grave", "warning", "info" */
    static QString severityName(Severity severity);

    /** { key, kind, severity ("grave", "warning", "info"), environment,
     *  area, title, detail, publicText, count, target { … }, actions
     *  [{ id, text, value }], ignorable } */
    QVariantMap toMap() const;
};

/** What a controller (an input device with mappings) is doing now: for the
 *  enabled ones, what ControlMapper::deviceStates() gives (item 4 «Los
 *  controladores MIDI se reconectan solos»: the one source of the health
 *  pilot and of «Revisar», SetupProbes::controllerStates()) */
struct SetupControllerState
{
    /** "plugin|name", as the mappings name their device */
    QString key;
    /** As Mapeos shows it (the name of its line) */
    QString name;
    /** "midi", "osc" or "dmx" */
    QString kind;
    /** The universe whose input it is, -1: not enabled */
    int universe = -1;
    /** Mappings on that device (not those on any device, nor the keys) */
    int mappings = 0;
    /** "ok"; "gone" (enabled, its line isn't there: it waits for it);
     *  "reopening" (item 4: it is being opened again); "failed" (there, but
     *  it doesn't open; "openFailed" is the same, as item 4's
     *  deviceStates() may name it); "disabled" (there, not enabled);
     *  "absent" (not enabled and not there) */
    QString state;
    /** With "failed": "input" (its input doesn't open) or "leds" (its
     *  input does, its LED output doesn't) */
    QString reason;
    /** (Parte 2 · 4) Its plugin finds new ports by itself while the program
     *  runs (the MIDI one on Windows): one plugged in is found, no start of
     *  the program again */
    bool watched = false;
};

/**
 * The probes of the setup (Parte 2 · 0.3 «One list of problems»): pure
 * functions that read the show and this computer and return its problems,
 * the same for «Revisar» (on demand) and for the health pilot (polled).
 *
 * The environment probes are cheap and never ask a plugin for its lines
 * (an Art-Net, sACN or OSC listing reads every network card of the
 * computer): they read the patches (lineName(), lineGone(), isOpen()), the
 * fixtures, the mappings and a NetworkWatcher snapshot. They never
 * reconnect, open, rescan or log anything.
 */
class SetupProbes
{
    Q_DECLARE_TR_FUNCTIONS(SetupProbes)

public:
    /*********************************************************************
     * Kinds and keys (shared by «Revisar», the pilot and the show file)
     *********************************************************************/
    /** Universes with fixtures and no output at all. Subject: the
     *  universes, 1-based ("2,5", "1-8") */
    static const char *const OutputNone;
    /** An output waits for its line, which isn't there (an interface
     *  unplugged, an address not on this computer). Subject "plugin|name" */
    static const char *const OutputWaiting;
    /** An output whose line is there but didn't open. Subject "plugin|name" */
    static const char *const OutputOpenFailed;
    /** The output the show asked for isn't on this computer: its plugin
     *  isn't installed, or a plugin without lines by name fell back to a
     *  line number this computer doesn't have. Subject "plugin/name" (the
     *  line number, "#3", when its name isn't known) */
    static const char *const OutputMissing;
    /** The network address of outputs or inputs went from this computer,
     *  or its card has no connection. Subject: the address */
    static const char *const NetworkDown;
    /** A controller with mappings isn't connected. Subject: its key */
    static const char *const ControllerMissing;
    /** A controller with mappings is connected and not enabled */
    static const char *const ControllerDisabled;
    /** A controller with mappings is there but doesn't open (its input or
     *  its LEDs) */
    static const char *const ControllerOpenFailed;
    /** A controller is being opened again (item 4): a warning */
    static const char *const ControllerReopening;
    /** (w6fix) A controller there and enabled whose LEDs the show sends to an
     *  output this computer lacks: they fell back to the line of their
     *  number, another device's (a warning). Subject: its key */
    static const char *const ControllerLeds;
    /** Fixtures standing in for a definition (or mode) this computer
     *  lacks (item 1). Subject "manufacturer/model/mode" */
    static const char *const FixturesStandIn;
    /** Fixtures of the file that weren't created (item 6). No subject */
    static const char *const FixturesNotLoaded;

    /* Parte 2 · 6: the content of the show (and its files) */
    /** Files of the show that aren't there (sounds, videos, pictures). No
     *  subject */
    static const char *const FilesMissing;
    /** Positioned fixtures outside the stage. Subject: their ids "3,7,9" */
    static const char *const PlanOutside;
    /** Fixtures (nearly) on the same spot of the plan. Subject: their ids */
    static const char *const PlanSameSpot;
    /** Fixtures the plan placed by itself at this opening. No subject */
    static const char *const PlanAutoPlaced;
    /** Channels Programar reads as something else. Subject: the type
     *  "manufacturer/model/mode" */
    static const char *const ChannelsMisread;
    /** Moving heads whose travel (or height) Follow supposes. Subject: the
     *  type */
    static const char *const FollowGuessed;
    /** The same name twice: fixtures, fixture groups, scenes (by their
     *  group of Live and type), groups of Live. Subject: the name, folded
     *  ("<group>/<type>/<name>" for the scenes) */
    static const char *const NamesFixtures;
    static const char *const NamesGroups;
    static const char *const NamesScenes;
    static const char *const NamesLiveGroups;
    /** Mappings that drive nothing (what they moved was deleted). Subject:
     *  their ids */
    static const char *const MappingsDead;
    /** Fixture types of the show with a newer revision on GDTF-Share (the
     *  saved list). Subject: "manufacturer/model:rid" of each, ',' */
    static const char *const GdtfNewer;
    /** Generic dimmers of several channels a table import made because the
     *  library had no such type. Subject: the table's type */
    static const char *const FixturesStandInImport;

    /** The areas, in the order of the lists */
    static const char *const AreaOutputs;
    static const char *const AreaNetwork;
    static const char *const AreaControllers;
    static const char *const AreaFixtures;
    static const char *const AreaFiles;
    static const char *const AreaPlan;
    static const char *const AreaFollow;
    static const char *const AreaChannels;
    static const char *const AreaNames;
    static const char *const AreaMappings;
    static const char *const AreaGdtf;

    /** «Mismo punto»: closer than this, in mm (decided: 5 cm) */
    static constexpr qreal SameSpotMm = 50.0;

    /** The kinds of the content of the show: «Está bien así» can mark them
     *  (saved in the show). Every other kind is of this computer, or a
     *  problem of the file that only a fix ends */
    static bool isContentKind(const QString &kind);
    /** $ids sorted, as the subject of a key: "3,7,9" */
    static QString idsKey(QList<quint32> ids);
    /** Names of fixtures for a text: the first five, then «and N more» */
    static QString namesText(const QStringList &names);

    static QString key(const QString &kind, const QString &subject = QString());
    static QString outputNoneKey(const QList<int> &universes);
    static QString outputWaitingKey(const QString &plugin, const QString &name);
    static QString outputOpenFailedKey(const QString &plugin, const QString &name);
    static QString outputMissingKey(const QString &plugin, const QString &name);
    static QString networkDownKey(const QString &address);
    static QString controllerMissingKey(const QString &deviceKey);
    static QString controllerDisabledKey(const QString &deviceKey);
    static QString controllerOpenFailedKey(const QString &deviceKey);
    static QString controllerReopeningKey(const QString &deviceKey);
    static QString controllerLedsKey(const QString &deviceKey);
    static QString fixturesStandInKey(const QString &manufacturer, const QString &model, const QString &mode);
    static QString fixturesNotLoadedKey();
    /** The kind of $key: what goes before ':' (all of it without one) */
    static QString kindOf(const QString &key);

    /** 0-based universes as the subject of a key, 1-based: "2,5", "1-8" */
    static QString universesKey(QList<int> universes);
    /** The same for a text: "2, 5", "1–8" */
    static QString universesText(QList<int> universes);

    /*********************************************************************
     * The environment: outputs, network, controllers
     *********************************************************************/
    /** An output the show asked for and didn't get (item 6's engine
     *  record, InputOutputMap::unmatchedPatches(), once it exists) */
    struct RequestedOutput
    {
        int universe = -1;
        QString plugin;
        QString name;
        /** Its plugin isn't installed */
        bool pluginMissing = false;
        /** Its place among the outputs of the universe in the show (the
         *  patch it fell back on: Universe::fallbackOutputPatch()) */
        int index = 0;
        /** The line the patch fell back on, as the patch knows it ("" none,
         *  or a number this computer doesn't have) */
        QString now = QString();
    };
    /** What the show asked for and didn't get (InputOutputMap::
     *  unmatchedPatches()), the outputs: one whose patch is on the line of
     *  the name it asked for now, open, is not one (it came) */
    static QList<RequestedOutput> requestedOutputs(InputOutputMap *io);

    /** The outputs of the universes: output.none (only universes with
     *  fixtures), output.waiting, output.openFailed, output.missing; one
     *  problem per output (its universes together). Grave when one of its
     *  universes has fixtures, a warning otherwise. count: the fixtures of
     *  its universes. $requested: what the show asked for and didn't get.
     *  A network address waited for that isn't in $snapshot (read, not
     *  empty) offers a way to another address of this computer: «Use
     *  192.168.18.80» (useAddress) when $watcher knows its card and that
     *  card has another address now (the network gave it one), else
     *  «Use another address…» (chooseAddress) among the others that are up */
    static QList<SetupProblem> outputs(Doc *doc, const QList<RequestedOutput> &requested = {},
                                       const NetworkWatcher::Snapshot &snapshot = {},
                                       const NetworkWatcher *watcher = nullptr);

    /** The network addresses of the outputs, inputs and LEDs of the
     *  network plugins (Art-Net, sACN, OSC) in $snapshot: network.down for
     *  an address that isn't there (the plugin still lists it) or whose
     *  card isn't up. One a patch waits for is output.waiting (one row,
     *  never two); the loopback is never one. An empty $snapshot is «not
     *  read yet»: nothing. Grave when its universes have fixtures or its
     *  devices mappings, a warning otherwise; count: those fixtures plus
     *  those mappings. $watcher (optional): the card an address was seen
     *  on, for «Use 192.168.18.80» when that card has another address now.
     *  $mappings: mappings per device (mappingsPerDevice()) */
    static QList<SetupProblem> network(Doc *doc, const NetworkWatcher::Snapshot &snapshot,
                                       const QHash<QString, int> &mappings = {},
                                       const NetworkWatcher *watcher = nullptr);

    /** The controllers: every enabled device as $mapper's deviceStates()
     *  gives it (gone, failed, ok: from the patches only; item 4) and every
     *  device with mappings. A device with mappings that isn't enabled is
     *  told apart only with $presentDevices (ControlMapper::devices(), which
     *  lists the lines of the plugins: read on demand, never on a timer):
     *  "disabled" when it is there, "absent" when not; without it, it isn't
     *  in the list */
    static QList<SetupControllerState> controllerStates(ControlMapper *mapper, InputOutputMap *io,
                                                        const QVariantList *presentDevices = nullptr);
    /** The problems of the controllers with mappings: controller.missing
     *  ("gone", "absent"), controller.disabled, controller.openFailed
     *  (grave) and controller.reopening (a warning). count: its mappings */
    static QList<SetupProblem> controllers(const QList<SetupControllerState> &states);
    /** The same, with the input patches the show asked for and didn't get
     *  ($io's unmatchedPatches()): a controller missing whose universe was
     *  left with the input of another device says which (its LEDs would go
     *  there too: «disable it in Mappings»). (w6fix) And the feedback asked
     *  for and not got: a controller "ok" with mappings whose LEDs fell back
     *  to another output (open, of another name) is controller.leds, a
     *  warning with «Turn its LEDs off» (ledsOff, value: its key). Only the
     *  request and the patch's own name: no plugin is asked */
    static QList<SetupProblem> controllers(const QList<SetupControllerState> &states, InputOutputMap *io);

    /*********************************************************************
     * The fixtures of the file, its files (Parte 2 · 6)
     *********************************************************************/
    /** fixtures.notLoaded: the fixtures of the file that weren't created
     *  (Doc::loadNotes()), without the ones patched again since (a fixture
     *  of that name at that address). Grave: saving loses them */
    static QList<SetupProblem> notLoaded(Doc *doc);
    /** fixtures.standIn: the fixtures standing in for a definition (or
     *  mode) this computer lacks (Fixture::isStandIn()), one per type: grave
     *  when one has several channels (it only goes dark), a warning when all
     *  have one (a plain dimmer, as before) */
    static QList<SetupProblem> standIns(Doc *doc);
    /** files.missing: $missing (DtcCore::missingFiles()), looked at
     *  $checkedAt. A warning: the show plays without them */
    static QList<SetupProblem> files(const QStringList &missing, const QDateTime &checkedAt);

    /*********************************************************************
     * The content of the show (Parte 2 · 6): «Está bien así» can mark it
     *********************************************************************/
    /** plan.outside (one row) and plan.sameSpot (a row per group closer
     *  than $sameSpotMm) */
    static QList<SetupProblem> plan(PatchManager *patch, Doc *doc, qreal sameSpotMm = SameSpotMm);
    /** plan.autoPlaced: the fixtures $ids the plan placed by itself when the
     *  show opened (the file didn't say where they are). Information */
    static QList<SetupProblem> autoPlaced(const QList<quint32> &ids, Doc *doc);
    /** follow.guessed: per type, the moving heads (not mirrors) whose
     *  pan/tilt travel Follow supposes, and the hung ones without a height */
    static QList<SetupProblem> follow(PatchManager *patch, Doc *doc);
    /** channels.misread: per type, the channels whose name is only a word
     *  of one function and that Programar reads as another one (strict:
     *  errs on silence). Information */
    static QList<SetupProblem> misread(Doc *doc);
    /** The word of a channel name's function, by the strict rule ("" none):
     *  "red", "pan", "zoom", "dimmer", "temperature"… (tests) */
    static QString strictFunction(const QString &channelName);
    /** names.*: the same name twice, case and spaces aside: fixtures,
     *  fixture groups, the visible scenes of one group of Live and one type,
     *  the groups of Live. Information */
    static QList<SetupProblem> names(Doc *doc, ZoneManager *zones);
    /** mappings.dead: the mappings that drive nothing any more. Information */
    static QList<SetupProblem> mappings(ControlMapper *mapper);
    /** gdtf.newer: $updates (GdtfShare::updates(), of the list saved at
     *  $listDate) of the types patched in the show. Never asks GDTF-Share.
     *  Information */
    static QList<SetupProblem> gdtf(const QVariantList &updates, const QDateTime &listDate, Doc *doc);
    /** fixtures.standInImport: per table type, the generic dimmers of more
     *  than one channel a patch import made because the library had no such
     *  type (PatchManager::importType()). A warning */
    static QList<SetupProblem> importStandIns(PatchManager *patch, Doc *doc);

    /** The environment part of «Revisar» (outputs, network and controllers,
     *  sorted: sort()), for the tests: SetupCheck::probe() builds its own
     *  list with the requested outputs and $io, and the health pilot calls
     *  outputs() without the requested outputs, network() and the
     *  one-argument controllers() itself (HealthMonitor::gather()).
     *  $presentDevices: as controllerStates() */
    static QList<SetupProblem> environmentProblems(DtcCore *core, const NetworkWatcher::Snapshot &snapshot,
                                                   const QVariantList *presentDevices = nullptr);
    /** The same with the snapshot of the core's NetworkWatcher (none read
     *  yet: no network problem) */
    static QList<SetupProblem> environmentProblems(DtcCore *core);

    /*********************************************************************
     * Helpers
     *********************************************************************/
    /** Mappings per device key: those with a device (not "any device") and
     *  not on the keyboard. Kept until the mappings change (revision()) */
    static QHash<QString, int> mappingsPerDevice(ControlMapper *mapper);
    /** Fixtures per universe, as IOManager::universeUse() counts them (a
     *  fixture going on into the next universe counts in both) */
    static QHash<int, int> fixturesPerUniverse(Doc *doc);

    /** Grave first, then warnings, then information; in each, by area
     *  (outputs, network, controllers, fixtures, then the others by name),
     *  then by the first universe, then by key */
    static void sort(QList<SetupProblem> &problems);
    /** toMap() of each */
    static QVariantList toVariantList(const QList<SetupProblem> &problems);
};

/**
 * «Ocultar por ahora»: the keys of problems hidden until the show is opened
 * again (clear()) or the environment changes (setEnvironment(): the IPv4
 * addresses of this computer, the DMX USB or MIDI lines; the owner also
 * calls clear() at a resume from sleep). SetupCheck (item 6) owns it; the
 * health pilot asks it. Never saved.
 */
class HiddenProblems : public QObject
{
    Q_OBJECT

public:
    explicit HiddenProblems(QObject *parent = nullptr);

    void hide(const QString &key);
    void unhide(const QString &key);
    bool isHidden(const QString &key) const;
    /** Sorted */
    QStringList keys() const;
    bool isEmpty() const;
    /** Every key shown again (the show opened again) */
    void clear();

    /** The environment now (environmentSignature()): when it differs from
     *  the one given before, every key is shown again. The first one only
     *  remembers it */
    void setEnvironment(const QString &signature);
    /** The IPv4 addresses of $snapshot and the $lines given (the DMX USB
     *  and MIDI ones, read by the owner when they change), as one text */
    static QString environmentSignature(const NetworkWatcher::Snapshot &snapshot,
                                        const QStringList &lines = QStringList());

    /** $problems without the hidden ones */
    QList<SetupProblem> visible(const QList<SetupProblem> &problems) const;

signals:
    void changed();

private:
    QSet<QString> m_keys;
    QString m_environment;
    bool m_hasEnvironment;
};

#endif
