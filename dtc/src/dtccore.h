/*
  DMX Total Control
  dtccore.h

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

#ifndef DTCCORE_H
#define DTCCORE_H

#include <QObject>
#include <QVariant>
#include <QUrl>
#include <QElapsedTimer>
#include <QDateTime>
#include <QSet>

// complete types are needed by the QML properties below
#include "patchmanager.h"
#include "zonemanager.h"
#include "programmer.h"
#include "iomanager.h"
#include "appsettings.h"
#include "fixturelibrary.h"
#include "effecteditor.h"
#include "timelineeditor.h"
#include "fxtools.h"
#include "remoteserver.h"
#include "updatechecker.h"
#include "showsurface.h"
#include "drivecontrol.h"
#include "livemixer.h"
#include "controlmapper.h"
#include "palettemanager.h"
#include "commandline.h"
#include "cuelisteditor.h"
#include "playbackmanager.h"
#include "timecodereader.h"
#include "powerguard.h"
#include "safetymanager.h"
#include "liverecall.h"
#include "scenetaps.h"
// Parte 2 · 1: the fixture definitions inside the show
#include "showfixtures.h"
// Parte 2 · 2 (w2a): the live snapshot and «Volver a lo que sonaba»
#include "livesnapshot.h"
#include "liveresume.h"
// Parte 2 · 2 (w2b): the start after an unexpected close
#include "startupstate.h"
// Parte 2 · 2 (w2c): «Contar el fallo»
#include "crashreport.h"

class QXmlStreamReader;
class QXmlStreamWriter;
class QTimer;
class Function;
class Doc;

#define KXMLDTCWorkspace QStringLiteral("Workspace")
#define KXMLDTCSection   QStringLiteral("DMXTotalControl")
#define KXMLDTCFolders   QStringLiteral("Folders")
#define KXMLDTCFolder    QStringLiteral("Folder")

/**
 * The application core: owns the engine (Doc) and the managers the
 * QML UI talks to. Shows are saved as QLC+ workspaces (.qxw) with an extra
 * section for DMX Total Control specific data, so the engine part stays
 * readable by QLC+.
 */
class DtcCore : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString appName READ appName CONSTANT)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString fileName READ fileName NOTIFY fileNameChanged)
    Q_PROPERTY(QString showTitle READ showTitle NOTIFY fileNameChanged)
    Q_PROPERTY(bool modified READ modified NOTIFY modifiedChanged)
    Q_PROPERTY(bool blackout READ blackout WRITE setBlackout NOTIFY blackoutChanged)
    Q_PROPERTY(int grandMaster READ grandMaster WRITE setGrandMaster NOTIFY grandMasterChanged)
    Q_PROPERTY(int runningFunctions READ runningFunctions NOTIFY runningFunctionsChanged)
    Q_PROPERTY(int bpm READ bpm WRITE setBpm NOTIFY bpmChanged)
    /** The BPM with its fractions (a tapped tempo); bpm is its whole number */
    Q_PROPERTY(qreal exactBpm READ exactBpm NOTIFY bpmChanged)
    /** How the buttons of the scenes act: "go" or "stop" (always one of them) */
    Q_PROPERTY(QString pressMode READ pressMode WRITE setPressMode NOTIFY pressModeChanged)
    /** Changes when a scene with steps that plays moves to another step, or
     *  an FX at the BPM of the show to another beat (stepOf) */
    Q_PROPERTY(int stepsRevision READ stepsRevision NOTIFY stepsChanged)
    /** The processor this application uses, in percent of the whole machine
     *  (all of its cores), looked at every two seconds. -1: unknown */
    Q_PROPERTY(int cpuLoad READ cpuLoad NOTIFY cpuLoadChanged)
    Q_PROPERTY(QVariantList functions READ functions NOTIFY functionsChanged)
    Q_PROPERTY(QStringList sceneFolders READ sceneFolders NOTIFY functionsChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

    Q_PROPERTY(ZoneManager *zones READ zones CONSTANT)
    Q_PROPERTY(PatchManager *patch READ patch CONSTANT)
    Q_PROPERTY(Programmer *programmer READ programmer CONSTANT)
    Q_PROPERTY(IOManager *io READ io CONSTANT)
    Q_PROPERTY(AppSettings *settings READ settings CONSTANT)
    Q_PROPERTY(FixtureLibrary *library READ library CONSTANT)
    Q_PROPERTY(EffectEditor *effects READ effects CONSTANT)
    Q_PROPERTY(TimelineEditor *timeline READ timeline CONSTANT)
    Q_PROPERTY(FxMacros *fxMacros READ fxMacros CONSTANT)
    Q_PROPERTY(RemoteServer *remote READ remote CONSTANT)
    Q_PROPERTY(UpdateChecker *updates READ updates CONSTANT)
    Q_PROPERTY(ShowSurface *surface READ surface CONSTANT)
    Q_PROPERTY(DriveControl *drive READ drive CONSTANT)
    Q_PROPERTY(LiveMixer *mixer READ mixer CONSTANT)
    Q_PROPERTY(ControlMapper *mapping READ mapping CONSTANT)
    Q_PROPERTY(PaletteManager *palettes READ palettes CONSTANT)
    Q_PROPERTY(CommandLine *commands READ commands CONSTANT)
    Q_PROPERTY(CuelistEditor *cuelists READ cuelists CONSTANT)
    Q_PROPERTY(PlaybackManager *playbacks READ playbacks CONSTANT)
    /** The MIDI timecode that comes in (Timecode cuelists) */
    Q_PROPERTY(TimecodeReader *timecode READ timecode CONSTANT)
    /** The computer during the show: kept awake, its battery, the USB ports */
    Q_PROPERTY(PowerGuard *power READ power CONSTANT)
    /** The protected special effects: armed or not, their fires */
    Q_PROPERTY(SafetyManager *safety READ safety CONSTANT)
    /** What Stop all stopped, brought back for some seconds (Ctrl+Z) */
    Q_PROPERTY(LiveRecall *recall READ recall CONSTANT)
    /** The fixture definitions the show carries, and its fixtures without
     *  theirs (Parte 2 · 1) */
    Q_PROPERTY(ShowFixtures *showFixtures READ showFixtures CONSTANT)
    /** What plays, kept on the disk every second when it changes (Parte 2 ·
     *  2, w2a; on only in the program that holds the lock) */
    Q_PROPERTY(LiveSnapshot *liveSnapshot READ liveSnapshot CONSTANT)
    /** «Volver a lo que sonaba» after an unexpected close (Parte 2 · 2, w2a) */
    Q_PROPERTY(LiveResume *liveResume READ liveResume CONSTANT)
    /** The start after a session that didn't end cleanly: what it decided,
     *  what the start-up dialogs show (Parte 2 · 2, w2b) */
    Q_PROPERTY(StartupState *startup READ startup CONSTANT)
    /** «Contar el fallo»: the text for GitHub, scrubbed (Parte 2 · 2, w2c) */
    Q_PROPERTY(CrashReport *crashReport READ crashReport CONSTANT)
    /** Stop all fades the functions out now (Options): a second Stop all
     *  stops them at once */
    Q_PROPERTY(bool stopFading READ stopFading NOTIFY stopFadingChanged)
    /** The time of that fade, ms */
    Q_PROPERTY(int stopFadeMs READ stopFadeMs NOTIFY stopFadingChanged)
    /** A session that crashed left the recovery copy of a show (its changes
     *  that weren't saved): it can be recovered. Of which show (its title)
     *  and when the copy was made */
    Q_PROPERTY(bool hasRecovery READ hasRecovery NOTIFY hasRecoveryChanged)
    Q_PROPERTY(QString recoveryShow READ recoveryShow NOTIFY hasRecoveryChanged)
    Q_PROPERTY(QString recoveryTime READ recoveryTime NOTIFY hasRecoveryChanged)
    /** When the autosave made the last recovery copy of the show (HH:mm),
     *  empty when there is none */
    Q_PROPERTY(QString lastAutosave READ lastAutosave NOTIFY lastAutosaveChanged)
    /** The files the open show names that are not there: its sounds, videos
     *  and pictures (paths of this machine) */
    Q_PROPERTY(QStringList missingFiles READ missingFiles NOTIFY missingFilesChanged)
    /** The cue lists of the QLC+ Virtual Console of the show, when it was
     *  opened (see qlcCueLists): they can become cuelists */
    Q_PROPERTY(int qlcCueListCount READ qlcCueListCount NOTIFY fileNameChanged)

public:
    explicit DtcCore(QObject *parent = nullptr);
    ~DtcCore();

    Doc *doc() const;
    ZoneManager *zones() const;
    PatchManager *patch() const;
    Programmer *programmer() const;
    IOManager *io() const;
    AppSettings *settings() const;
    FixtureLibrary *library() const;
    EffectEditor *effects() const;
    TimelineEditor *timeline() const;
    FxMacros *fxMacros() const;
    RemoteServer *remote() const;
    UpdateChecker *updates() const;
    ShowSurface *surface() const;
    DriveControl *drive() const;
    LiveMixer *mixer() const;
    ControlMapper *mapping() const;
    PaletteManager *palettes() const;
    CommandLine *commands() const;
    CuelistEditor *cuelists() const;
    PlaybackManager *playbacks() const;
    TimecodeReader *timecode() const;
    PowerGuard *power() const;
    SafetyManager *safety() const;
    LiveRecall *recall() const;
    ShowFixtures *showFixtures() const;
    // (Parte 2 · 2, w2a)
    LiveSnapshot *liveSnapshot() const { return m_liveSnapshot; }
    LiveResume *liveResume() const { return m_liveResume; }
    // (Parte 2 · 2, w2b)
    StartupState *startup() const { return m_startup; }
    // (Parte 2 · 2, w2c)
    CrashReport *crashReport() const { return m_crashReport; }
    bool stopFading() const;
    int stopFadeMs() const;
    /** (w2fix) One more at every Stop all and «Liberar grupos», whatever
     *  they stopped (what comes after a fade of «Volver» checks it) */
    int stopSerial() const { return m_stopSerial; }

    QString appName() const;
    QString appVersion() const;

    QString fileName() const;
    QString showTitle() const;
    bool modified() const;
    QString lastError() const;

    bool blackout() const;
    void setBlackout(bool enable);

    /** Grand master, 0 - 255 */
    int grandMaster() const;
    void setGrandMaster(int value);

    int runningFunctions() const;

    /** Project tempo, used by the scenes that follow the BPM */
    int bpm() const;
    void setBpm(int bpm);
    qreal exactBpm() const;
    /** Tap tempo: the BPM follows the spacing of the taps (TapRow), with its
     *  fractions. Each press is a beat: the beat of the show goes to it, also
     *  at the same tempo (MasterTimer::anchorBeat). $now: the time of the
     *  press in ms (-1: the clock) */
    Q_INVOKABLE void tapTempo(qint64 now = -1);

    /** The buttons of the scenes (Live, SHOW, mappings, the phone): "go" (a
     *  press starts it, the next ones mark its rhythm; it never stops it) or
     *  "stop" (a press stops it), one of the two always. Not saved: "go" each
     *  time the program starts. Anything else is ignored (the toggle of a
     *  group alone, SceneTaps::Toggle, isn't a mode of the program) */
    QString pressMode() const;
    void setPressMode(const QString &mode);
    /** The step (or cue) each scene with steps that plays is on, or the beats
     *  of an FX scene at the BPM of the show (FXScene::beats): the rhythm bar
     *  of its buttons alternates when it moves. -1: it doesn't play, or takes
     *  no rhythm. stepsChanged when one moves, starts or stops */
    Q_INVOKABLE int stepOf(quint32 id) const;
    int stepsRevision() const;
    int cpuLoad() const;
    /** The same for every one: ID -> step (the remote) */
    QHash<quint32, int> steps() const;

    /** [{ id, name, type }] */
    QVariantList functions() const;

    Q_INVOKABLE void newShow();
    Q_INVOKABLE bool openShow(const QUrl &url);
    Q_INVOKABLE bool saveShow(const QUrl &url = QUrl());
    /** Bring the patch and/or the scenes (with their groups) of another show
     *  into this one. The scenes go on the fixtures of this show that match
     *  theirs. @return what was imported, empty on error (see lastError) */
    Q_INVOKABLE QString importFromShow(const QUrl &url, bool patch, bool scenes);

    /** Every cuelist, for a copy for QLC+, by name: [{ id, name, cues, lost }],
     *  lost: what QLC+ won't get of it in $format ("sequence" or "chaser"),
     *  one line each; with $controls, of its keys and controller buttons too */
    Q_INVOKABLE QVariantList qlcExportInfo(const QString &format, bool controls = false) const;
    /** DMX Total Control: what a copy for QLC+ of the whole show says, one
     *  line each (its protected special effects: QLC+ has no gate) */
    Q_INVOKABLE QStringList qlcCopyWarnings() const;
    /** Where a copy for QLC+ goes first: "<show title> (QLC+).qxw" in the
     *  folder of the show */
    Q_INVOKABLE QUrl qlcCopyUrl() const;
    /**
     * Save a copy of the show for QLC+ in $url: the cuelists $ids become
     * QLC+ steps with their IDs, so what plays them (super scenes, racks,
     * groups) plays the steps. The show open doesn't change (its file, its
     * modified state, its backup, the recent shows).
     * @param options format: "sequence" (one step list, the default) or
     *        "chaser" (a scene for each cue); virtualConsole (true): a Cue
     *        List for each one in the Virtual Console; controls (false): its
     *        buttons take the keys and the controller buttons of the GO,
     *        Back, Pause/Back and Release of the cuelist
     * @return false on error (see lastError)
     */
    Q_INVOKABLE bool saveCopyForQlc(const QUrl &url, const QVariantList &ids, const QVariantMap &options);
    /** What the last copy for QLC+ wrote beside it: the fixture definitions
     *  QLC+ needs (.qxf, Parte 2 · 1) and those it couldn't write; empty
     *  when there were none */
    Q_INVOKABLE QString qlcCopyNote() const;

    /**
     * What of a QLC+ show can become cuelists: the cue lists of its Virtual
     * Console first, then the chasers and sequences none of them plays (see
     * QlcExchange::candidates). Of this show, or of the show $url.
     * @return [{ key ("vc:<index>" or "fn:<id>"), kind ("vcCueList",
     *         "Chaser" or "Sequence"), name, functionId, steps, warnings
     *         (what doesn't play the same), exists (the name of a cuelist of
     *         this show with its name, or ""), enabled, checked (as the
     *         dialog starts) }], empty on error (see lastError)
     */
    Q_INVOKABLE QVariantList qlcCueLists(const QUrl &url = QUrl());
    /**
     * Make cuelists of the $keys of qlcCueLists($url). From another show only
     * the cuelists come in, on the fixtures of this show that match theirs.
     * @param options replace (this show only, false): the cuelists take the
     *        place and the ID of their steps; playbacks (true): on the free
     *        playbacks of the current page; controls (false): the keys and
     *        controller buttons of their Cue Lists become mappings
     * @return what was made, empty on error (see lastError)
     */
    Q_INVOKABLE QString importQlcCueLists(const QUrl &url, const QVariantList &keys, const QVariantMap &options);
    int qlcCueListCount() const;

    /** Open the last show of the previous session, if the settings ask for it */
    void openStartupShow();

    bool hasRecovery() const;
    QString recoveryShow() const;
    QString recoveryTime() const;
    /** Open the recovery copy: a show that had a file keeps its file name
     *  (Save writes it), and it is modified */
    Q_INVOKABLE bool recoverShow();
    /** «Descartar» (the copy offered is deleted: an explicit answer; older
     *  ones go aside) */
    Q_INVOKABLE void discardRecovery();
    /** Parte 2 · 2 (w2b): the recovery copy offered goes aside
     *  (autosave/apartadas, «Copias de recuperación»), never deleted: until
     *  its show is saved, or 30 days. @return where it is now, empty when
     *  none was offered */
    Q_INVOKABLE QString keepRecoveryAside();
    /** The recovery copy offered and its show ("" untitled); empty: none */
    QString pendingRecoveryFile() const { return m_hasRecovery ? m_pendingRecovery : QString(); }
    QString pendingRecoveryShow() const { return m_hasRecovery ? m_pendingShow : QString(); }
    /** Where the autosave puts the recovery copy of $show (the developer
     *  options of the start make one before the core exists) */
    static QString recoveryCopyFor(const QString &show) { return recoveryFileFor(show); }
    QString lastAutosave() const;

    /** Where a file dialog of $kind starts. "show" (open, save, import from
     *  a show): the folder of the show open, else of the most recent show,
     *  else showsFolder(). Other kinds ("image", "audio"...): the folder
     *  used last for that kind, else as for a show */
    Q_INVOKABLE QUrl dialogFolder(const QString &kind) const;
    /** $file (or folder) was chosen in a file dialog of $kind: the next one
     *  of that kind starts in its folder */
    Q_INVOKABLE void dialogUsed(const QString &kind, const QUrl &file);
    /** Documents/DMXTotalControl, made if it isn't there */
    QString showsFolder() const;
    /** (tests: a folder of their own instead of the documents of the user) */
    void setShowsFolder(const QString &folder);

    QStringList missingFiles() const;
    /** Look for the missing files by their name in $folder and below: the
     *  show uses the ones found. @return how many were found */
    Q_INVOKABLE int locateMissingFiles(const QUrl &folder);

    /** Stop every running function (panic), but what faders of the SHOW
     *  hold up. What played can be brought back for some seconds (recall).
     *  With a fade in the options the functions fade out in it; a second
     *  Stop all during it stops them at once */
    Q_INVOKABLE void stopAll();
    /** «Release groups»: every group lets its scenes go (but what faders
     *  of the SHOW hold up); they can be brought back for some seconds */
    Q_INVOKABLE void releaseGroups();
    /** Before the program closes: everything stops and lets its channels
     *  go, and the outputs get to send the stage at rest */
    void releaseOutput();

    Q_INVOKABLE void renameFunction(quint32 id, const QString &name);
    Q_INVOKABLE void deleteFunction(quint32 id);
    /** Set the fade in/out times, in ms, of a function */
    Q_INVOKABLE void setFunctionFades(quint32 id, int fadeIn, int fadeOut);
    /** Playback priority, 0 - 10 */
    Q_INVOKABLE void setFunctionPriority(quint32 id, int priority);
    Q_INVOKABLE QVariantMap functionInfo(quint32 id) const;

    /** Folders to sort the scenes: the ones created here (even empty)
     *  and the ones the scenes use (the function path), by name */
    QStringList sceneFolders() const;
    /** Create an empty folder. False if the name is empty or taken */
    Q_INVOKABLE bool addSceneFolder(const QString &name);
    /** Rename a folder, moving its scenes. Into an existing one, they merge */
    Q_INVOKABLE bool renameSceneFolder(const QString &name, const QString &newName);
    /** Remove a folder: its scenes stay, out of any folder */
    Q_INVOKABLE void removeSceneFolder(const QString &name);
    /** Put scenes in a folder ("" = no folder) */
    Q_INVOKABLE void setFunctionFolder(const QVariantList &ids, const QString &folder);

    /** Put a text on the clipboard */
    Q_INVOKABLE void copyToClipboard(const QString &text);

    /** A page of the manual (docs/manual, built in): its Markdown text, or
     *  an empty string. $name: "programar", "index"... */
    Q_INVOKABLE QString manualPage(const QString &name) const;
    /** The same page as HTML for the help panel: its pictures $width wide */
    Q_INVOKABLE QString manualHtml(const QString &name, int width) const;
    /** The part of that page before its place $anchor (a line
     *  <a id="$anchor"></a>, the heading whose anchor is $anchor, or else a
     *  heading whose words are those of $anchor: "control-remoto" is
     *  «## Control remoto»), as manualHtml: the panel
     *  scrolls down by its height. Empty when the page has no such place,
     *  or it is at its top */
    Q_INVOKABLE QString manualHtmlBefore(const QString &name, const QString &anchor, int width) const;
    /** Where the place $anchor of the page $markdown starts (as
     *  manualHtmlBefore finds it), -1: it has none */
    static qsizetype manualAnchorAt(const QString &markdown, const QString &anchor);
    /** The anchor the links of the manual write for its heading $heading,
     *  as GitHub and the web site make it: small letters, the spaces as
     *  hyphens, without punctuation («Options d’un bouton»:
     *  "options-dun-bouton"). manualAnchorAt compares by this rule too */
    static QString manualAnchor(const QString &heading);
    /** The language the manual is shown in ("en", "de"...): the one of the app
     *  where it is translated; empty: the original, in Spanish */
    Q_INVOKABLE QString manualLanguage() const;
    /** The language of the translation of the interface that was loaded
     *  ("es", "de_DE"...; empty: none, the interface is in English). The
     *  manual follows it. Not set: the language of the locale */
    void setUiLanguage(const QString &language);
    /** The example shows installed with the program: [{ name, url }] */
    Q_INVOKABLE QVariantList examples() const;

    /** The URL of a local file (a path with '#' or '%' stays a path) */
    Q_INVOKABLE QUrl localFileUrl(const QString &path) const;

    /** Write a control property from C++, so its QML binding is kept (sliders: keys, double click) */
    Q_INVOKABLE void setControlValue(QObject *control, qreal value);

    /** The functions Stop all stops: played on their own (a button, a
     *  playback, a group, the editors), not inside another one. What it
     *  takes to bring back (LiveRecall) is chosen by the same rule */
    static bool playsOnItsOwn(const Function *f);

signals:
    void fileNameChanged();
    void modifiedChanged();
    void blackoutChanged();
    void grandMasterChanged();
    void runningFunctionsChanged();
    void functionsChanged();
    void lastErrorChanged();
    void bpmChanged();
    void pressModeChanged();
    void stepsChanged();
    void cpuLoadChanged();
    /** Emitted on every beat, to flash the BPM indicator */
    void beat();
    void hasRecoveryChanged();
    void lastAutosaveChanged();
    void missingFilesChanged();
    /** An autosave couldn't write the show: nothing protects it */
    void autosaveFailed(const QString &error);
    void stopFadingChanged();

private slots:
    void slotStepsTick();
    void slotCpuTick();
    void slotAutosave();
    void slotAutosaveSettingsChanged();
    void slotGrandMasterModeChanged();
    void slotLiveEditChanged();
    void slotFunctionRemoved(quint32 id);
    /** functionsChanged and modifiedChanged, but not for each function a
     *  show cleared or loading adds or removes: openShow and newShow tell
     *  them once, at the end */
    void slotFunctionsChanged();
    void slotModified();

private:
    void initDoc();
    /** What Stop all stops: the groups, then every function but what the
     *  faders of the SHOW hold up (the FX of the programmer go on) */
    void stopFunctions();
    /** What the faders of the SHOW hold up and what plays inside it (its
     *  steps, its tracks): Stop all doesn't stop nor fade it */
    QSet<quint32> keptByFaders() const;
    /** An empty show; $restart: the output goes on (the stage at rest).
     *  Opening a show doesn't restart it: a frame of the empty universes
     *  would go out before the new show is loaded */
    void clearShow(bool restart = true);
    /** Look at which files of the show are missing (missingFiles) */
    void checkFiles();
    bool loadWorkspace(QXmlStreamReader &reader);
    void loadSection(QXmlStreamReader &reader);
    /** The QLC+ Virtual Console of the show, empty when it has none */
    QByteArray virtualConsole() const;
    void setFileName(const QString &fileName);
    void setLastError(const QString &error);
    /** What a copy for QLC+ writes in place of the show (saveCopyForQlc) */
    struct QlcCopy;
    /** Write the show to $path; with $copy, the copy for QLC+ instead */
    bool writeWorkspace(const QString &path, const QlcCopy *copy = nullptr);
    /** The sections of QLC+ a copy for QLC+ writes: the Virtual Console with
     *  the Cue Lists of $copy */
    QList<QByteArray> qlcSections(const QlcCopy &copy) const;
    /** The cuelists $ids in the order of their Cue Lists: the ones on
     *  playbacks by page and slot, then the others by name */
    QList<Cuelist *> qlcOrder(const QVariantList &ids) const;
    /** Open $file as the show $show (its file name; empty: untitled). The
     *  files it names are relative to the folder of $show (of $file when
     *  untitled) */
    bool loadShow(const QString &file, const QString &show);
    /** The recovery copy of the show open (see recoveryFileFor()) */
    QString recoveryFilePath() const;
    /** Where the autosave puts the recovery copy of $show: autosave.qxw for
     *  an untitled show, autosave/<name>-<hash of its path>.qxw beside it
     *  for a show with a file (with a .path file that names the show) */
    static QString recoveryFileFor(const QString &show);
    /** Look for the recovery copy a session that crashed left */
    void findRecovery();
    /** Remove a recovery copy (and the file that names its show) */
    static void removeRecovery(const QString &file);
    /** Remove every recovery copy but the ones in $keep ($aside: they go
     *  aside instead, never deleted; Parte 2 · 2, w2b) */
    static void removeRecoveries(const QStringList &keep = QStringList(), bool aside = false);
    // (Parte 2 · 2, w2b: the start opens a copy put aside, as the show it was)
    friend class StartupState;

private:
    Doc *m_doc;
    ZoneManager *m_zones;
    PatchManager *m_patch;
    Programmer *m_programmer;
    IOManager *m_io;
    AppSettings *m_settings;
    FixtureLibrary *m_library;
    EffectEditor *m_effects;
    TimelineEditor *m_timeline;
    FxMacros *m_fxMacros;
    RemoteServer *m_remote;
    UpdateChecker *m_updates;
    ShowSurface *m_surface;
    DriveControl *m_drive;
    LiveMixer *m_mixer;
    ControlMapper *m_mapping;
    PaletteManager *m_palettes;
    CommandLine *m_commands;
    CuelistEditor *m_cuelists;
    PlaybackManager *m_playbacks;
    TimecodeReader *m_timecode;
    PowerGuard *m_power;
    SafetyManager *m_safety = nullptr;
    LiveRecall *m_recall = nullptr;
    ShowFixtures *m_showFixtures = nullptr;
    // (Parte 2 · 2, w2a)
    LiveSnapshot *m_liveSnapshot = nullptr;
    LiveResume *m_liveResume = nullptr;
    // (Parte 2 · 2, w2b)
    StartupState *m_startup = nullptr;
    // (Parte 2 · 2, w2c)
    CrashReport *m_crashReport = nullptr;
    /** What the last copy for QLC+ wrote beside it (qlcCopyNote()) */
    QString m_qlcCopyNote;
    /** Stop all with a fade: while it fades (single shot of its time) */
    QTimer *m_stopFade = nullptr;
    int m_stopFadeMs = 0;
    int m_stopSerial = 0;
    QTimer *m_autosaveTimer;
    /** The steps of the scenes with steps that play (the beats of the FX at
     *  the BPM of the show), looked at every frame or so */
    QTimer *m_stepsTimer = nullptr;
    QHash<quint32, int> m_steps;
    int m_stepsRevision = 0;
    QTimer *m_cpuTimer = nullptr;
    QElapsedTimer m_cpuClock;
    qint64 m_cpuTime = -1;
    int m_cpuLoad = -1;
    bool m_hasRecovery;
    QStringList m_missingFiles;
    /** See setUiLanguage(): null until it is set */
    QString m_uiLanguage;
    /** The shows (paths, see showKey) whose version before the first save
     *  of this session is kept as .bak: once per show and session */
    QSet<QString> m_backedUp;
    /** The recovery copy of the show open, made by the autosave (or the one
     *  recovered): it goes when the show is saved, closed or replaced */
    QString m_recoveryFile;
    /** The recovery copy a session that crashed left, its show (empty:
     *  untitled) and when it was made, while it is offered (m_hasRecovery) */
    QString m_pendingRecovery;
    QString m_pendingShow;
    QDateTime m_pendingTime;
    /** See setShowsFolder() */
    QString m_showsFolder;
    /** The show is being cleared (its functions all go) */
    bool m_clearing;
    QString m_lastAutosave;
    /** The sections of the workspace this application doesn't use (QLC+
     *  Virtual Console, Simple Desk...), written back as they were read */
    QList<QByteArray> m_foreignSections;
    /** See qlcCueListCount() */
    int m_qlcCueListCount = 0;
    QElapsedTimer m_tapTimer;
    qint64 m_tapLast = -1;
    TapRow m_tapRow;
    /** Folders created by the user, so the empty ones are kept */
    QStringList m_folders;

    QString m_fileName;
    QString m_lastError;
};

#endif
