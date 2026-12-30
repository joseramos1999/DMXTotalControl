/*
  DMX Total Control
  dtccore.cpp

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

#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QStandardPaths>
#include <QBuffer>
#include <QCollator>
#include <QGuiApplication>
#include <QQuickItem>
#include <QClipboard>
#include <QFileInfo>
#include <QTimer>
#include <QTime>
#include <QSaveFile>
#include <QCryptographicHash>
#include <QLocale>
#include <QFile>
#include <QDir>
#include <QDirIterator>
#include <QThread>
#include <QSet>
#include <QRegularExpression>
#include <QTextDocument>
#include <QCoreApplication>
#include <QUrl>
#include <QScopeGuard>
#include <QDebug>
#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

#include "dtccore.h"
#include "zonemanager.h"
#include "patchmanager.h"
#include "programmer.h"
#include "effectexchange.h"
#include "qlcexchange.h"
#include "showparts.h"
#include "timelineeditor.h"
#include "zone.h"
#include "scenetaps.h"
#include "cpuload.h"
#include "iomanager.h"
// (Parte 2 · 4: the MIDI ports looked at again after a sleep)
#include "midiwatcher.h"
#include "touchmenu.h"
#include "sessionlog.h"
#include "sessionguard.h"
// Parte 2 · prueba (w7): the folders of a test copy (--profile)
#include "dtcpaths.h"

#include "qlcfixturedefcache.h"
#include "grandmaster.h"
#include "qlcmodifierscache.h"
#include "audioplugincache.h"
#include "rgbscriptscache.h"
#include "inputoutputmap.h"
#include "ioplugincache.h"
#include "qlcioplugin.h"
#include "outputpatch.h"
#include "mastertimer.h"
#include "qlcconfig.h"
#include "function.h"
#include "fxscene.h"
#include "fixturegroup.h"
#include "rgbmatrix.h"
#include "rgbimage.h"
#include "audio.h"
#include "video.h"
#include "sequence.h"
#include "chaserstep.h"
#include "scene.h"
#include "cuelist.h"
#include "showfunction.h"
#include "track.h"
#include "show.h"
#include "qlcfile.h"
#include "fixture.h"
#include "doc.h"

/* Parte 2 · 3a (w3fix): what a recovery copy says the session it is of said
 * of a newer show, on its root (the autosave writes it, never a Save: the
 * copy itself is written by this program, 1/1 with its Creator) */
#define KXMLDTCNewerShow          QStringLiteral("DtcNewerShow")
#define KXMLDTCNewerVersion       QStringLiteral("DtcNewerVersion")
#define KXMLDTCNewerSafety        QStringLiteral("DtcNewerSafety")
#define KXMLDTCNewerFile          QStringLiteral("DtcNewerFile")
#define KXMLDTCNewerSafetyDropped QStringLiteral("DtcNewerSafetyDropped")
#define KXMLDTCNewerSafetyKeptIn  QStringLiteral("DtcNewerSafetyKeptIn")

/** Where the autosave keeps its recovery copies */
static QString recoveryFolder()
{
    // (w7: the data folder, or a test copy's own)
    return DtcPaths::dataFolder();
}

/** A recovery copy of the autosave: not a show of the user (nor one of the
 *  recent shows, nor where the file dialogs start) */
static bool isRecoveryCopy(const QString &path)
{
    const QString folder = DtcPaths::fileKey(recoveryFolder());
    const QString parent = DtcPaths::fileKey(QFileInfo(path).absolutePath());
    return parent == folder || parent == folder + "/autosave";
}

/** Parte 2 · 3b: the files of the show open for its copy in the second
 *  folder, by where they are (below showFilePaths()) */
static ShowBackup::ShowFiles backupFilesOf(const DtcCore *core, const QString &show);

DtcCore::DtcCore(QObject *parent)
    : QObject(parent)
    , m_doc(nullptr)
    , m_settings(new AppSettings(this))
    , m_library(nullptr)
    , m_power(nullptr)
    , m_hasRecovery(false)
    , m_clearing(false)
{
    // Parte 2 · 1: a fixture whose mode has another channel count than the
    // show saved is a stand-in of the channels saved (the values of its
    // scenes and cues on them stay, the next fixture stays where it is):
    // shows, imports and effects alike
    Fixture::setStrictChannelCount(true);
    initDoc();
    // (the definitions the shows carry: before anything is loaded)
    m_showFixtures = new ShowFixtures(m_doc, this);
    // (w1b: «Añadir a mi biblioteca» writes into its folders)
    m_showFixtures->setLibrary(m_library);
    connect(m_library, &FixtureLibrary::libraryChanged, m_showFixtures, &ShowFixtures::forgetSerialized);
    // (w1a2) a definition that comes (an import, a download, the editor):
    // the stand-ins of its type get it, the report follows
    connect(m_library, &FixtureLibrary::libraryChanged, m_showFixtures, &ShowFixtures::resolveStandIns);

    // Parte 2 · 3a: the versions of the show, written and listed in workers.
    // What a Save couldn't keep is said once per show and error in a
    // session (the show *is* saved); the first version ever, once
    m_versions = new ShowVersions(this);
    connect(m_versions, &ShowVersions::versionWritten, this, [this](const QString &, const QString &, int) {
        if (m_settings->versionsTold())
            return;
        m_settings->setVersionsTold(true);
        emit saveNotice(tr("Show saved · its previous version stays in «Previous versions» (the ▾ of Open)"),
                        QStringLiteral("info"));
    });
    connect(m_versions, &ShowVersions::versionFailed, this,
            [this](const QString &show, const QString &error, const QString &logError, bool forced, const QString &backup) {
        // (w3fix) a version kept on purpose («Volver a esta versión», a
        // confirmed «Guardar encima»: their question said the show there is
        // kept) is always said, as an error, with the .bak this Save made
        if (forced)
        {
            const QString name = QFileInfo(show).completeBaseName();
            emit saveNotice(backup.isEmpty()
                                ? tr("“%1” was saved, but the show it replaced couldn't be kept in «Previous versions» (%2)")
                                      .arg(name, error)
                                : tr("“%1” was saved, but the show it replaced couldn't be kept in «Previous versions» (%2). It is still in %3")
                                      .arg(name, error, QDir::toNativeSeparators(backup)),
                            QStringLiteral("error"));
            return;
        }
        // (w3fix: by the failure in English, which names no file: the text
        // on the screen names the version, whose time changes at each Save)
        const QString told = DtcPaths::fileKey(show) + QLatin1Char('\n') + (logError.isEmpty() ? error : logError);
        if (m_versionFailuresTold.contains(told))
            return;
        m_versionFailuresTold.insert(told);
        emit saveNotice(tr("Show saved, but without its previous version: %1").arg(error), QStringLiteral("warning"));
    });

    m_zones = new ZoneManager(m_doc, this);
    m_patch = new PatchManager(m_doc, this);
    m_programmer = new Programmer(m_doc, m_zones, this);
    m_palettes = new PaletteManager(m_doc, m_programmer, m_patch, this);
    m_programmer->setPalettes(m_palettes);
    // Follow: where the heads are
    m_programmer->setPatch(m_patch);
    connect(m_programmer, &Programmer::blindChanged, this, &DtcCore::feedBlind);
    // cuelists record from the programmer, with its palettes
    m_cuelists = new CuelistEditor(m_doc, m_programmer, m_zones, m_palettes, this);
    m_commands = new CommandLine(m_doc, m_programmer, m_patch, m_palettes, this);
    // GO, RECORD, CUE 3... on the command line work on the selected cuelist
    m_commands->setCuelists(m_cuelists);
    m_io = new IOManager(m_doc, this);
    m_effects = new EffectEditor(m_doc, m_programmer, m_zones, this);
    // (the default priority of the scenes it makes)
    m_effects->setSettings(m_settings);
    connect(m_palettes, &PaletteManager::looksOutdated, m_effects, &EffectEditor::forgetHistory);
    m_timeline = new TimelineEditor(m_doc, m_programmer, this);
    m_fxMacros = new FxMacros(m_programmer, this);
    // (FX ola B: its favourites, on this computer)
    m_fxMacros->setSettings(m_settings);
    // pages of playbacks: cuelists and scenes with GO, flash and a fader;
    // Record on a playback records into its cuelist
    m_playbacks = new PlaybackManager(m_doc, m_programmer, m_cuelists, m_settings, this);
    // (PB 3 selects a playback; GO and BACK go through the playbacks)
    m_commands->setPlaybacks(m_playbacks);
    // the timecode that comes in, for the Timecode cuelists
    m_timecode = new TimecodeReader(m_doc, this);
    m_surface = new ShowSurface(m_doc, m_zones, this);
    // a scene a fader of the SHOW holds up: only that fader stops it, not
    // a playback releasing it, nor trying it or stopping it in the editors
    auto heldByFader = [this](quint32 id) { return m_surface->holds(id); };
    m_playbacks->setHeldByFader(heldByFader);
    m_effects->setHeldByFader(heldByFader);
    m_timeline->setHeldByFader(heldByFader);
    m_drive = new DriveControl(m_doc, this);
    m_tempo = new TempoSource(m_doc, m_drive, this);
    m_music = new MusicLevels(m_drive, this);
    m_timecode->listenTo(m_drive);
    m_messages = new MessageSender(this, this);
    m_liveUpdate = new LiveUpdate(this);
    m_clone = new FixtureClone(this);
    m_patch->setRetyper([this](const QList<PatchManager::NewType> &types, const std::function<void()> &apply) {
        return m_clone->retype(types, apply);
    });
    m_patch->setTypeAdder([this](const QList<QByteArray> &gdtf) { return m_library->addGdtf(gdtf); });
    m_commands->setCopyFrom([this](const QList<quint32> &from) { return m_clone->toProgrammer(from); });
    m_stage = new StageItems(m_doc, m_patch, this);
    m_mixer = new LiveMixer(m_doc, this);
    m_surface->setMixer(m_mixer);
    // the protected special effects (CO2, flames...): the gate of the output
    // of each universe, armed by hand, never saved armed
    m_safety = new SafetyManager(m_doc, m_patch, m_settings, this);
    m_patchHistory = new PatchHistory(this);
    m_patch->setRecorder([this](const QString &text, const QVariantList &ids, const QString &key, bool programs) {
        return m_patchHistory->record(text, ids, key, programs);
    });
    // (Program › Park: the values of the programmer, parked at the output)
    m_safety->setProgrammer(m_programmer);
    // (the show stop: no strobe of the mixer while it lasts)
    m_safety->setMixer(m_mixer);
    // (the output never lets anything but a scene, a cuelist or a chaser fire
    // them: the mixer and the effects made from the selection leave them out,
    // so the screens tell the truth and nothing records them by mistake)
    auto isProtected = [this](quint32 id) { return m_patch->isProtected(id); };
    m_mixer->setIsProtected(isProtected);
    connect(m_patch, &PatchManager::protectionChanged, m_mixer, &LiveMixer::updateProtection);
    m_effects->setIsProtected(isProtected);
    m_mapping = new ControlMapper(this, this);
    new TouchMenu(this);
    m_surface->setCore(this);
    // what Stop all stopped, brought back for some seconds (before the
    // remote control: it tells the phones)
    m_recall = new LiveRecall(this, this);
    m_stopFade = new QTimer(this);
    m_stopFade->setSingleShot(true);
    connect(m_stopFade, &QTimer::timeout, this, &DtcCore::stopFadingChanged);
    // (brought back during the fade of Stop all: the next Stop all is a new
    // one, with its fade, not the one that stops at once. w2fix: «Volver a
    // lo que sonaba» too, which relaunches without a recall)
    connect(m_recall, &LiveRecall::relaunched, this, [this]() {
        if (m_stopFade->isActive())
        {
            m_stopFade->stop();
            emit stopFadingChanged();
        }
    });
    // Parte 2 · 2 (w2a): what plays, kept on the disk (off until main() of
    // the program that holds the lock turns it on), and «Volver a lo que
    // sonaba» after an unexpected close (before the remote control: it
    // tells the phones)
    m_liveSnapshot = new LiveSnapshot(this, this);
    m_liveResume = new LiveResume(this, this);
    // (w2b: the start after a session that didn't end cleanly, and the
    // markers of this one: opening a show, bringing back what played)
    m_startup = new StartupState(this, this);
    // (w2c: «Contar el fallo», the text for GitHub: nothing is ever sent)
    m_crashReport = new CrashReport(this, this);
    m_remote = new RemoteServer(this, this);
    // updates from the releases on GitHub (main() starts the check)
    m_updates = new UpdateChecker(this);

    // the session log: one line with the outputs and inputs once a show is
    // loaded and on each change (the report of a fault tells them from the
    // last one), never twice the same; read from the patches only
    QTimer *ioTold = new QTimer(this);
    ioTold->setSingleShot(true);
    ioTold->setInterval(300);
    connect(ioTold, &QTimer::timeout, this, [this, ioTold]() {
        if (m_doc->isClearingOrLoading())
        {
            ioTold->start();
            return;
        }
        const QString remote = m_remote == nullptr || m_remote->running() == false
                ? QStringLiteral("remote off")
                : QStringLiteral("remote on, %1 phone(s)").arg(m_remote->clients());
        const QString line = QStringLiteral("I/O: ") + m_io->summary() + QStringLiteral("; ") + remote;
        if (line == ioTold->property("told").toString())
            return;
        ioTold->setProperty("told", line);
        qCInfo(lcDtc).noquote() << line;
    });
    auto tellIo = [ioTold]() { ioTold->start(); };
    connect(m_io, &IOManager::universesChanged, ioTold, tellIo);
    connect(m_mapping, &ControlMapper::devicesChanged, ioTold, tellIo);
    connect(m_remote, &RemoteServer::runningChanged, ioTold, tellIo);
    connect(m_remote, &RemoteServer::clientsChanged, ioTold, tellIo);
    // ... and what a check for updates found (the version only: never an
    // address, never the message of the screen)
    auto updateState = std::make_shared<int>(m_updates->state());
    connect(m_updates, &UpdateChecker::changed, this, [this, updateState]() {
        const int state = m_updates->state();
        if (state == *updateState)
            return;
        const int before = *updateState;
        *updateState = state;
        switch (state)
        {
        case UpdateChecker::UpToDate:
            qCInfo(lcDtc).noquote() << "update check: up to date, version" << m_updates->currentVersion();
            break;
        case UpdateChecker::Available:
            qCInfo(lcDtc).noquote() << "update check: version" << m_updates->latestVersion() << "available";
            break;
        case UpdateChecker::Ready:
            qCInfo(lcDtc).noquote() << "update: version" << m_updates->latestVersion() << "downloaded and verified";
            break;
        case UpdateChecker::Failed:
            qCWarning(lcDtc) << (before == UpdateChecker::Downloading ? "update: the download failed"
                                                                      : "update check failed");
            break;
        default:
            break;
        }
    });
    // the LEDs of the known controllers (APC note offs, APC mini mk2 Session
    // mode, APC40 mkII Ableton mode), once the event loop runs
    QTimer::singleShot(0, m_mapping, &ControlMapper::initControllers);

    connect(m_settings, SIGNAL(liveEditChanged()), this, SLOT(slotLiveEditChanged()));
    slotLiveEditChanged();

    connect(m_settings, SIGNAL(grandMasterModeChanged()), this, SLOT(slotGrandMasterModeChanged()));
    slotGrandMasterModeChanged();

    // Pulse listens to the audio input chosen in the options at once
    connect(m_settings, &AppSettings::audioInputChanged, m_drive, &DriveControl::restartInput);

    // the computer during the show: Windows keeps it awake and its screen on
    // (Options), and the battery and the USB ports are looked at (only read)
    m_power = new PowerGuard(m_settings, this);
    // Parte 2 · 4: back from sleep, Windows lists the USB devices again: the
    // MIDI ports are looked at, as for a device plugged in; a moment later
    // the controllers whose ports stayed listed are opened again and ready
    // again, as «Buscar de nuevo» does (their handles may have died)
    connect(m_power, &PowerGuard::resumed, m_io->midiWatcher(), &MidiWatcher::poke);
    connect(m_power, &PowerGuard::resumed, m_mapping, &ControlMapper::afterResume);
    // (a port there that didn't open, open now at a 3 s look: said)
    connect(m_io->midiWatcher(), &MidiWatcher::portsRetried, m_mapping, &ControlMapper::slotPortsRetried);

    // Parte 2 · 3b: each Save also copied into a second folder, in its
    // worker (started only when it is on, or a copy of the last session
    // waits). The files it takes: those of the show under its folder
    m_backup = new ShowBackup(m_settings, this);
    m_backup->setFilesSource([this](const QString &show) { return backupFilesOf(this, show); });
    connect(this, &DtcCore::fileNameChanged, m_backup, [this]() { m_backup->setCurrentShow(m_fileName); });

    // «Visualizador 3D» (ola 1): the 3D visualizer, a program of its own,
    // opened from here; linked, it gets the DMX output (sACN to this
    // computer only) and the show's file (loadShow: showOpened)
    m_visualizer = new VisualizerLink(m_doc, this);
    connect(this, &DtcCore::fileNameChanged, m_visualizer, [this]() { m_visualizer->setShowFile(m_fileName); });
    m_dmxInputs = new DmxInputs(this, this);

    // Parte 2 · 6: «Revisar el montaje» (after all it looks at)
    m_check = new SetupCheck(this, this);

    // Parte 2 · 5: the health pilot, after all it reads (the outputs, the
    // mappings, the power, the remote, the check of the opening); «Contar el
    // fallo» tells its last problems (their public texts)
    m_health = new HealthMonitor(this, this);
    m_crashReport->setHistorySource([this](int count) {
        return m_health != nullptr ? m_health->historyForReport(count) : QStringList();
    });
    // (Parte 2 · 3b: the second copy waiting or failing; its texts for the
    // phone and the report name no folder)
    m_health->setBackupSource([this]() { return m_backup != nullptr ? m_backup->healthReading() : QVariantMap(); });
    // (the pad of the pilot follows it at once, not on the next feedback tick)
    connect(m_health, SIGNAL(changed()), m_mapping, SLOT(slotFeedback()));

    // A session that didn't end cleanly may have left the recovery copy of
    // the show it had open (its changes that weren't saved): it is offered.
    // After a clean exit what is left there goes aside (Parte 2 · 2, w2b: a
    // copy is never deleted unasked). The session before: as main() read it
    // (SessionGuard: the program that holds the lock writes the markers;
    // without the lock, nothing); without it (the tests) the marker here
    const bool legacy = SessionGuard::mode() == SessionGuard::Unset;
    const bool unclean = legacy ? m_settings->sessionRunning() : SessionGuard::previous().unclean;
    if (unclean)
        findRecovery();
    // (w2fix: a launch without the lock touches nothing there: the copies
    // are the program's that holds it, which may be offering one now. w4b:
    // Off is a screenshot (w4fix: a run with --grab itself), or a test; no
    // real launch runs without the lock)
    if (m_hasRecovery == false && SessionGuard::mode() != SessionGuard::Off)
        removeRecoveries(QStringList(), true);
    if (unclean)
        qCInfo(lcDtc).noquote() << "the last session did not end cleanly:"
                                << (m_hasRecovery ? "recovery copy offered, " + QFileInfo(m_pendingRecovery).absoluteFilePath()
                                                  : QStringLiteral("no recovery copy"));
    if (legacy)
        m_settings->setSessionRunning(true);

    // the buttons of the scenes start them (GO) each time the program starts
    SceneTaps::setMode(SceneTaps::Go);

    // the rhythm bars of the buttons: the steps of what plays, about every frame
    m_stepsTimer = new QTimer(this);
    m_stepsTimer->setInterval(40);
    connect(m_stepsTimer, SIGNAL(timeout()), this, SLOT(slotStepsTick()));
    m_stepsTimer->start();

    // the processor it takes (a slow computer, too many effects)
    m_cpuTimer = new QTimer(this);
    m_cpuTimer->setInterval(2000);
    connect(m_cpuTimer, SIGNAL(timeout()), this, SLOT(slotCpuTick()));
    m_cpuTime = processCpuTime();
    // (Parte 2 · 5: and the whole computer's, for the health pilot)
    if (systemCpuTimes(&m_systemBusyMs, &m_systemTotalMs) == false)
        m_systemBusyMs = m_systemTotalMs = -1;
    m_cpuClock.start();
    m_cpuTimer->start();

    m_autosaveTimer = new QTimer(this);
    connect(m_autosaveTimer, SIGNAL(timeout()), this, SLOT(slotAutosave()));
    connect(m_settings, SIGNAL(autosaveChanged()), this, SLOT(slotAutosaveSettingsChanged()));
    slotAutosaveSettingsChanged();
}

DtcCore::~DtcCore()
{
    // (nothing looks at the steps of what is torn down)
    if (m_stepsTimer != nullptr)
        m_stepsTimer->stop();
    // (Parte 2 · 5: nor the health pilot, with the autosave: a show that goes
    // is not a problem of the live show)
    if (m_health != nullptr)
        m_health->stop();
    m_autosaveTimer->stop();
    // (Parte 2 · 6: nor the check of the setup at what goes)
    delete m_check;
    m_check = nullptr;
    // Parte 2 · 2 (w2a): no live snapshot while it closes (the last one
    // stays until the real end, below); no offer after a crash any more
    if (m_liveSnapshot != nullptr)
        m_liveSnapshot->stop();
    delete m_liveResume;
    m_liveResume = nullptr;
    // («Visualizador 3D»: no more DMX to it, its source let go at once; the
    // visualizer stays open. Before the Doc, which goes before the children)
    delete m_visualizer;
    m_visualizer = nullptr;

    // everything stops before the program goes: the fixtures keep the stage
    // at rest, not the last look (most keep the last frame they got). While
    // it waits for the outputs nothing else runs: no autosave (of changes the
    // user chose not to save), no feedback to the controllers (they go dark
    // just after)
    m_autosaveTimer->stop();
    if (m_cpuTimer != nullptr)
        m_cpuTimer->stop();
    m_mapping->stopFeedback();
    releaseOutput();

    // the remote control first: it reads everything
    delete m_remote;
    m_remote = nullptr;
    // (Parte 2 · 5: then the health pilot the remote read, before the
    // mappings whose pad shows it)
    delete m_health;
    m_health = nullptr;
    // (what Stop all stopped: nothing to bring back)
    delete m_recall;
    m_recall = nullptr;
    // (before the plugins of the Doc)
    delete m_dmxInputs;
    m_dmxInputs = nullptr;

    // (disarmed by releaseOutput: the universes keep the layers disarmed)
    delete m_safety;
    m_safety = nullptr;

    // the controllers don't stay lit: their LEDs go off while the MIDI
    // outputs are still open
    m_mapping->lightsOff();

    // the palettes, the command line, the playbacks and the cuelist editor
    // work on the programmer
    delete m_commands;
    m_commands = nullptr;
    delete m_playbacks;
    m_playbacks = nullptr;
    delete m_cuelists;
    m_cuelists = nullptr;
    m_programmer->setPalettes(nullptr);
    m_programmer->setPatch(nullptr);
    delete m_palettes;
    m_palettes = nullptr;

    // stop the output before tearing down what feeds it
    delete m_programmer;
    m_programmer = nullptr;
    // the identify output of the patch, too: Doc is deleted before the other children
    delete m_patch;
    m_patch = nullptr;
    // and the audio input of the pulses and of the beats (first: its thread
    // tells them to the tempo)
    delete m_drive;
    m_drive = nullptr;
    delete m_tempo;
    m_tempo = nullptr;
    delete m_music;
    m_music = nullptr;
    // and the movement speed faders of the SHOW
    delete m_surface;
    m_surface = nullptr;
    m_zones->clear();

    m_doc->masterTimer()->stop();
    m_doc->inputOutputMap()->saveDefaults();

    // Parte 2 · 3b: the copy in the second folder that runs: no new one, a
    // show file being written gets its moment, then it is cancelled; 3 s at
    // most (a hung stick: its thread is left). What isn't done stays in
    // backup/pending, for the next start
    m_backup->shutdown(3000);

    // a clean exit (the show saved or not, as the user said): its recovery
    // copy is not needed any more. (Parte 2 · 2, w2b: Windows ending the
    // session asked nothing: the copy and what played stay, for the next
    // start as after a crash; main() ends the markers)
    const bool windowsEnds = SessionGuard::windowsEnds();
    // (w2fix: a launch without the lock, Off, leaves the copies alone: one
    // of the same show is also the copy of the program that holds it)
    if (m_recoveryFile.isEmpty() == false && windowsEnds == false && SessionGuard::mode() != SessionGuard::Off)
        removeRecovery(m_recoveryFile);
    if (SessionGuard::mode() == SessionGuard::Unset)
        m_settings->setSessionRunning(false);
    // Parte 2 · 2 (w2a): the real end: the live snapshot goes (a clean exit
    // offers nothing to bring back)
    if (m_liveSnapshot != nullptr && windowsEnds == false)
        m_liveSnapshot->end();
    delete m_liveSnapshot;
    m_liveSnapshot = nullptr;
}

void DtcCore::initDoc()
{
    Q_ASSERT(m_doc == nullptr);
    m_doc = new Doc(this);

    // (a show cleared or loading: told once, at the end)
    connect(m_doc, SIGNAL(modified(bool)), this, SLOT(slotModified()));
    connect(m_doc, SIGNAL(functionAdded(quint32)), this, SLOT(slotFunctionsChanged()));
    connect(m_doc, SIGNAL(functionRemoved(quint32)), this, SLOT(slotFunctionRemoved(quint32)));
    connect(m_doc, SIGNAL(functionRemoved(quint32)), this, SLOT(slotFunctionsChanged()));
    connect(m_doc, SIGNAL(functionNameChanged(quint32)), this, SLOT(slotFunctionsChanged()));
    connect(m_doc, SIGNAL(functionReplaced(quint32)), this, SLOT(slotFunctionsChanged()));
    connect(m_doc->masterTimer(), SIGNAL(functionListChanged()),
            this, SIGNAL(runningFunctionsChanged()));
    connect(m_doc->inputOutputMap(), SIGNAL(blackoutChanged(bool)),
            this, SIGNAL(blackoutChanged()));
    connect(m_doc->inputOutputMap(), SIGNAL(grandMasterValueChanged(uchar)),
            this, SIGNAL(grandMasterChanged()));
    connect(m_doc->inputOutputMap(), SIGNAL(bpmNumberChanged(int)), this, SIGNAL(bpmChanged()));
    connect(m_doc->inputOutputMap(), SIGNAL(beat()), this, SIGNAL(beat()));

    /* User fixtures first, so that they override system fixtures. (Parte 2
     * · 2, w2b: not in a safe start, after three crashes in a row while
     * starting: neither the user's folder nor its GDTF and Open Fixture
     * Library downloads; our generics yes. A show brings its own types) */
    const bool userFixtures = SessionGuard::safeStart() < 2;
    if (userFixtures)
        m_doc->fixtureDefCache()->load(QLCFixtureDefCache::userDefinitionDirectory());
    m_doc->fixtureDefCache()->loadMap(QLCFixtureDefCache::systemDefinitionDirectory());
    m_library = new FixtureLibrary(m_doc, this);
    if (userFixtures)
        m_library->loadExtraDefinitions();
    else if (FixtureLibrary::genericDefinitionDirectory().exists())
        m_doc->fixtureDefCache()->load(FixtureLibrary::genericDefinitionDirectory());

    m_doc->modifiersCache()->load(QLCModifiersCache::systemTemplateDirectory(), true);
    m_doc->modifiersCache()->load(QLCModifiersCache::userTemplateDirectory());

    m_doc->rgbScriptsCache()->load(RGBScriptsCache::systemScriptsDirectory());
    m_doc->rgbScriptsCache()->load(RGBScriptsCache::userScriptsDirectory());

    /* I/O plugins: DMX USB, Art-Net, E1.31, MIDI, OSC... */
    m_doc->ioPluginCache()->load(IOPluginCache::systemPluginDirectory());
    // the DMX USB interfaces come and go (IOManager, hot plug), and so do the
    // network cards (a show opened on a computer without 192.168.18.75, a
    // cable plugged in later: NetworkWatcher): each universe goes back to its
    // line by its name, never to another one, and waits for it meanwhile
    IOManager::markLinesByName(m_doc->ioPluginCache()->plugin("DMX USB"));
    for (const char *network : { "ArtNet", "E1.31", "OSC" })
        IOManager::markLinesByName(m_doc->ioPluginCache()->plugin(network), true);
    // Parte 2 · 4: the MIDI controllers too (their ports are numbered anew
    // when one comes or goes: a show saved without a Bluetooth pad would
    // open the pad by number). On Windows its rescans keep the ports still
    // there open (it sets KPluginKeepsOpenLines itself, together with the
    // rule that a port open already for a universe is open)
    IOManager::markLinesByName(m_doc->ioPluginCache()->plugin("MIDI"));
    m_doc->audioPluginCache()->load(QLCFile::systemDirectory(AUDIOPLUGINDIR, KExtPlugin));

    m_doc->inputOutputMap()->loadProfiles(InputOutputMap::userProfileDirectory());
    m_doc->inputOutputMap()->loadProfiles(InputOutputMap::systemProfileDirectory());
    m_doc->inputOutputMap()->loadDefaults();

    m_doc->inputOutputMap()->setBeatGeneratorType(InputOutputMap::Internal);
    m_doc->inputOutputMap()->startUniverses();
    m_doc->masterTimer()->start();

    qInfo() << "Fixture definitions:" << m_doc->fixtureDefCache()->manufacturers().count() << "manufacturers;"
            << "output plugins:" << m_doc->inputOutputMap()->outputPluginNames();
}

Doc *DtcCore::doc() const
{
    return m_doc;
}

ZoneManager *DtcCore::zones() const
{
    return m_zones;
}

PatchManager *DtcCore::patch() const
{
    return m_patch;
}

Programmer *DtcCore::programmer() const
{
    return m_programmer;
}

IOManager *DtcCore::io() const
{
    return m_io;
}

AppSettings *DtcCore::settings() const
{
    return m_settings;
}

FixtureLibrary *DtcCore::library() const
{
    return m_library;
}

EffectEditor *DtcCore::effects() const
{
    return m_effects;
}

TimelineEditor *DtcCore::timeline() const
{
    return m_timeline;
}

FxMacros *DtcCore::fxMacros() const
{
    return m_fxMacros;
}

RemoteServer *DtcCore::remote() const
{
    return m_remote;
}

UpdateChecker *DtcCore::updates() const
{
    return m_updates;
}

ShowSurface *DtcCore::surface() const
{
    return m_surface;
}

DriveControl *DtcCore::drive() const
{
    return m_drive;
}

TempoSource *DtcCore::tempo() const
{
    return m_tempo;
}

MusicLevels *DtcCore::music() const
{
    return m_music;
}

MessageSender *DtcCore::messages() const
{
    return m_messages;
}

StageItems *DtcCore::stage() const
{
    return m_stage;
}

QStringList DtcCore::pictures() const
{
    QStringList pictures = m_surface->images();
    const QString plan = m_stage->picture().value("file").toString();
    if (plan.isEmpty() == false && pictures.contains(plan) == false)
        pictures.append(plan);
    return pictures;
}

LiveMixer *DtcCore::mixer() const
{
    return m_mixer;
}

ControlMapper *DtcCore::mapping() const
{
    return m_mapping;
}

PaletteManager *DtcCore::palettes() const
{
    return m_palettes;
}

CommandLine *DtcCore::commands() const
{
    return m_commands;
}

CuelistEditor *DtcCore::cuelists() const
{
    return m_cuelists;
}

PlaybackManager *DtcCore::playbacks() const
{
    return m_playbacks;
}

TimecodeReader *DtcCore::timecode() const
{
    return m_timecode;
}

PowerGuard *DtcCore::power() const
{
    return m_power;
}

SafetyManager *DtcCore::safety() const
{
    return m_safety;
}

void DtcCore::slotLiveEditChanged()
{
    m_programmer->setLivePriority(m_settings->liveEditPriority());
    m_programmer->setReleaseMode(m_settings->liveEditRelease());
}

QString DtcCore::appName() const
{
    return QString(APPNAME);
}

QString DtcCore::appVersion() const
{
    return QString(APPVERSION);
}

bool DtcCore::testCopy() const
{
    return DtcPaths::profile().isEmpty() == false;
}

QString DtcCore::fileName() const
{
    return m_fileName;
}

QString DtcCore::showTitle() const
{
    // (Parte 2 · 3a: «EDC (versión 2026-11-20 18.40)», a file name too)
    if (m_fileName.isEmpty() && m_version.isValid())
        return ShowVersions::title(m_version.show, m_version.time);
    if (m_fileName.isEmpty())
        return tr("Untitled show");
    return QFileInfo(m_fileName).completeBaseName();
}

void DtcCore::setFileName(const QString &fileName)
{
    if (fileName == m_fileName)
        return;
    m_fileName = fileName;
    emit fileNameChanged();
    followVersions();
}

bool DtcCore::modified() const
{
    return m_doc->isModified();
}

QString DtcCore::lastError() const
{
    return m_lastError;
}

void DtcCore::setLastError(const QString &error)
{
    m_lastError = error;
    emit lastErrorChanged();
}

bool DtcCore::blackout() const
{
    return m_doc->inputOutputMap()->blackout();
}

void DtcCore::setBlackout(bool enable)
{
    if (enable != m_doc->inputOutputMap()->blackout())
        qCInfo(lcDtc) << (enable ? "Blackout on" : "Blackout off");
    m_doc->inputOutputMap()->setBlackout(enable);
}

int DtcCore::grandMaster() const
{
    return m_doc->inputOutputMap()->grandMasterValue();
}

void DtcCore::setGrandMaster(int value)
{
    m_doc->inputOutputMap()->setGrandMasterValue(uchar(qBound(0, value, 255)));
}

int DtcCore::bpm() const
{
    return m_doc->inputOutputMap()->bpmNumber();
}

void DtcCore::setBpm(int bpm)
{
    bpm = qBound(20, bpm, 300);
    m_tempo->hold();
    // (a tapped tempo with fractions is no whole number yet)
    if (qFuzzyCompare(qreal(bpm), exactBpm()))
        return;
    m_doc->inputOutputMap()->setBpmNumber(bpm);
    m_doc->setModified();
}

qreal DtcCore::exactBpm() const
{
    return m_doc->inputOutputMap()->bpm();
}

void DtcCore::tapTempo(qint64 now)
{
    if (m_tapTimer.isValid() == false)
        m_tapTimer.start();
    if (now < 0)
        now = m_tapTimer.elapsed();
    const qint64 since = m_tapLast >= 0 ? now - m_tapLast : -1;
    // (a double click, a bouncing pad: one press, for the tempo and the beat)
    if (since >= 0 && since < 100)
        return;
    m_tapLast = now;
    m_tempo->hold();
    // each press is a beat of the show: its beat goes to it, at the same
    // tempo too (the FX at the BPM of the show, the chases on it)
    m_doc->masterTimer()->anchorBeat();
    // a pause longer than 2 s starts a new tap sequence
    if (since < 0 || since > 2000)
    {
        m_tapRow.clear();
        return;
    }
    // the tempo with its fractions (127.6 is no 128: that drifts from the
    // music); a press far off it keeps it
    const qreal period = m_tapRow.add(qreal(since));
    if (period <= 0)
        return;
    const qreal bpm = qBound(20.0, 60000.0 / period, 300.0);
    if (qFuzzyCompare(bpm, exactBpm()))
        return;
    m_doc->inputOutputMap()->setBpm(bpm);
    m_doc->setModified();
}

void DtcCore::beatOne()
{
    m_doc->masterTimer()->anchorBeat(true);
}

void DtcCore::nudgeBpm(qreal by)
{
    m_tempo->hold();
    const qreal bpm = qBound(20.0, qRound((exactBpm() + by) * 10) / 10.0, 300.0);
    if (qFuzzyCompare(bpm, exactBpm()))
        return;
    m_doc->inputOutputMap()->setBpm(bpm);
    m_doc->setModified();
}

QString DtcCore::pressMode() const
{
    switch (SceneTaps::mode())
    {
        case SceneTaps::Go: return QStringLiteral("go");
        case SceneTaps::Stop: return QStringLiteral("stop");
        default: return QStringLiteral("toggle");
    }
}

void DtcCore::setPressMode(const QString &mode)
{
    // GO or Stop, always one of them
    if (mode != "go" && mode != "stop")
        return;
    const SceneTaps::Mode wanted = mode == "go" ? SceneTaps::Go : SceneTaps::Stop;
    if (wanted == SceneTaps::mode())
        return;
    SceneTaps::setMode(wanted);
    qCInfo(lcDtc) << (wanted == SceneTaps::Go ? "the buttons of the scenes: GO" : "the buttons of the scenes: Stop");
    emit pressModeChanged();
}

void DtcCore::feedBlind()
{
    // (Blind just now: its FX stop at the next tick, then they come here)
    if (m_programmer->blind() && m_programmer->isFxRunning())
        return;
    const QList<Universe *> universes = m_doc->inputOutputMap()->universes();
    bool wanted = false;
    for (int u = 0; m_programmer->blind() && wanted == false && u < universes.count(); u++)
        for (int i = 0; i < universes.at(u)->outputPatchesCount(); i++)
            wanted = wanted || universes.at(u)->outputPatch(i)->blindPreview();
    if (wanted == false && m_blindFed == false)
        return;
    m_blindFed = wanted;
    const QVector<QByteArray> frames = wanted ? m_programmer->previewFrames() : QVector<QByteArray>();
    for (int u = 0; u < universes.count(); u++)
        universes.at(u)->setPreview(frames.value(u));
}

void DtcCore::slotStepsTick()
{
    feedBlind();
    // the step (cue) of every scene with steps that plays (a playing one with
    // no step yet: 0, so its bar shows); an FX scene at the BPM of the show,
    // its beats
    QHash<quint32, int> now;
    for (Function *f : m_doc->functions())
    {
        if (f->isRunning() == false || SceneTaps::tappable(f) == false)
            continue;
        int step = 0;
        if (Chaser *chaser = qobject_cast<Chaser *>(f))
            step = chaser->currentStepIndex();
        else if (Cuelist *cuelist = qobject_cast<Cuelist *>(f))
            step = cuelist->status().current;
        else if (FXScene *fx = qobject_cast<FXScene *>(f))
            step = fx->beats();
        now.insert(f->id(), qMax(0, step));
    }
    if (now == m_steps)
        return;
    m_steps = now;
    m_stepsRevision++;
    emit stepsChanged();
}

int DtcCore::stepOf(quint32 id) const
{
    return m_steps.value(id, -1);
}

int DtcCore::stepsRevision() const
{
    return m_stepsRevision;
}

int DtcCore::cpuLoad() const
{
    return m_cpuLoad;
}

void DtcCore::slotCpuTick()
{
    const qint64 time = processCpuTime();
    const qint64 elapsed = m_cpuClock.restart();
    int load = -1;
    if (time >= 0 && m_cpuTime >= 0 && elapsed > 0)
    {
        // (as the task manager shows it: of all the cores together)
        const int cores = qMax(1, QThread::idealThreadCount());
        load = qBound(0, int(qRound64(100.0 * qreal(time - m_cpuTime) / qreal(elapsed) / cores)), 100);
    }
    m_cpuTime = time;
    // Parte 2 · 5: the whole computer (another program, a visualizer, takes
    // the processor too), from the same two readings
    int system = -1;
    qint64 busy = -1, total = -1;
    if (systemCpuTimes(&busy, &total))
    {
        if (m_systemTotalMs >= 0 && total > m_systemTotalMs)
            system = qBound(0, int(qRound64(100.0 * qreal(busy - m_systemBusyMs) / qreal(total - m_systemTotalMs))), 100);
        m_systemBusyMs = busy;
        m_systemTotalMs = total;
    }
    if (load != m_cpuLoad || system != m_systemCpuLoad)
    {
        m_cpuLoad = load;
        m_systemCpuLoad = system;
        emit cpuLoadChanged();
    }
}

QHash<quint32, int> DtcCore::steps() const
{
    return m_steps;
}

int DtcCore::runningFunctions() const
{
    // the FX of the programmer are live edits, not a scene
    int count = m_doc->masterTimer()->runningFunctions();
    return m_programmer->isFxRunning() ? qMax(0, count - 1) : count;
}

QVariantList DtcCore::functions() const
{
    QVariantList list;
    for (Function *f : m_doc->functions())
    {
        // hide the internal functions (e.g. sequences' bound scenes)
        if (f->isVisible() == false)
            continue;

        QVariantMap info;
        info.insert("id", f->id());
        info.insert("name", f->name());
        info.insert("type", Function::typeToString(f->type()));
        info.insert("priority", f->priority());
        info.insert("folder", f->path(true));
        list.append(info);
    }
    return list;
}

QVariantMap DtcCore::functionInfo(quint32 id) const
{
    QVariantMap info;
    Function *f = m_doc->function(id);
    if (f == nullptr)
        return info;

    info.insert("id", f->id());
    info.insert("name", f->name());
    info.insert("type", Function::typeToString(f->type()));
    info.insert("fadeIn", f->fadeInSpeed());
    info.insert("fadeOut", f->fadeOutSpeed());
    info.insert("priority", f->priority());
    info.insert("running", f->isRunning());
    // whether it takes a rhythm tapped on its button (steps, cuelists, FX at
    // the BPM of the show), and that rhythm (ms a step, 0: none)
    const bool tappable = SceneTaps::tappable(f);
    info.insert("tap", tappable ? f->tapPeriod() : 0u);
    info.insert("tappable", tappable);
    if (Cuelist *cuelist = qobject_cast<Cuelist *>(f))
        info.insert("cueCount", cuelist->cueCount());
    return info;
}

QVariantList DtcCore::playingNow() const
{
    // where it comes from, as LiveRecall::take sees it: what a flash holds
    // pressed (the SHOW, the phone, a pad, Live; a playback's also on a scene
    // that was already playing), what a fader of the SHOW holds up, the
    // first group that plays it
    QSet<quint32> flashes = m_surface->flashScenes();
    flashes.unite(m_mapping->flashScenes());
    QHash<quint32, QString> groupOf;
    for (int i = 0; i < m_zones->count(); i++)
    {
        Zone *zone = m_zones->zone(i);
        flashes.unite(zone->pressedFlashes());
        for (const quint32 fid : zone->activeFunctions())
            if (groupOf.contains(fid) == false)
                groupOf.insert(fid, zone->name());
    }
    const QSet<quint32> held = m_surface->heldScenes();

    QVariantList list;
    for (Function *f : m_doc->functions())
    {
        // (what Stop all stops: the same rule)
        if (f->isVisible() == false || f->isRunning() == false || f->stopped() || playsOnItsOwn(f) == false)
            continue;
        const quint32 fid = f->id();
        // its Intensity: the overrides (a playback, a group, a fader of the
        // SHOW) times its own value (the dimmer of a scene). A super scene
        // has one per track, all at the same level; one without tracks none
        const qreal level = f->attributes().isEmpty() ? 1.0 : f->getAttributeValue(Function::Intensity);
        QString cue;
        QString cueName;
        if (Cuelist *cuelist = qobject_cast<Cuelist *>(f))
        {
            // the cue on stage by its uid (cues recorded or deleted before it
            // move it to another index)
            const Cuelist::Status status = cuelist->status();
            const int index = status.current >= 0 ? cuelist->indexOfUid(status.currentUid) : -1;
            if (index >= 0)
            {
                const Cuelist::Cue on = cuelist->cueAt(index);
                cue = Cuelist::numberToString(on.number);
                cueName = on.name;
            }
        }
        list.append(QVariantMap({ { "id", fid },
                                  { "name", f->name() },
                                  { "type", Function::typeToString(f->type()) },
                                  { "level", qBound(0.0, level, 1.0) },
                                  { "paused", f->isPaused() },
                                  { "group", groupOf.value(fid) },
                                  { "playback", f->isStartedBy(PlaybackManager::playbackParent()) },
                                  { "held", held.contains(fid) },
                                  { "flash", flashes.contains(fid) || m_playbacks->startedByFlash(fid)
                                                 || m_playbacks->flashHeld(fid) },
                                  { "cue", cue },
                                  { "cueName", cueName } }));
    }
    return list;
}

void DtcCore::renameFunction(quint32 id, const QString &name)
{
    Function *f = m_doc->function(id);
    if (f == nullptr || name.trimmed().isEmpty())
        return;
    f->setName(name.trimmed());
    m_doc->setModified();
}

void DtcCore::deleteFunction(quint32 id)
{
    Function *f = m_doc->function(id);
    if (f == nullptr)
        return;
    f->stopAndWait();

    // what was made only for this function goes with it
    quint32 boundScene = Function::invalidId();
    quint32 fxGroup = FixtureGroup::invalidId();
    if (Sequence *sequence = qobject_cast<Sequence *>(f))
        boundScene = sequence->boundSceneID();
    if (RGBMatrix *matrix = qobject_cast<RGBMatrix *>(f))
    {
        FixtureGroup *group = m_doc->fixtureGroup(matrix->fixtureGroup());
        if (group != nullptr && (group->name().endsWith(" (FX)") || group->name().endsWith(" (FX 2D)")))
            fxGroup = group->id();
    }

    // its blocks in the super scenes go (a playing super scene forgets them
    // and plays on): a function made later may get its ID. (The timeline
    // editor follows functionRemoved)
    for (Function *other : m_doc->functionsByType(Function::ShowType))
    {
        Show *show = qobject_cast<Show *>(other);
        if (show == nullptr || other == f)
            continue;
        for (Track *track : show->tracks())
        {
            for (ShowFunction *sf : track->showFunctions())
            {
                if (sf->functionID() == id)
                    track->removeShowFunction(sf, true);
            }
        }
    }

    m_doc->deleteFunction(id);

    // only when nothing else uses it (QLC+ steps can be bound to a user scene)
    if (boundScene != Function::invalidId())
        EffectEditor::deleteBoundScene(m_doc, boundScene);
    if (fxGroup != FixtureGroup::invalidId())
    {
        bool shared = false;
        for (Function *other : m_doc->functionsByType(Function::RGBMatrixType))
        {
            RGBMatrix *m = qobject_cast<RGBMatrix *>(other);
            if (m != nullptr && m->fixtureGroup() == fxGroup)
                shared = true;
        }
        if (shared == false)
            m_doc->deleteFixtureGroup(fxGroup);
    }
}

void DtcCore::setFunctionFades(quint32 id, int fadeIn, int fadeOut)
{
    Function *f = m_doc->function(id);
    if (f == nullptr)
        return;
    f->setFadeInSpeed(uint(qMax(0, fadeIn)));
    f->setFadeOutSpeed(uint(qMax(0, fadeOut)));
    m_doc->setModified();
}

void DtcCore::setFunctionPriority(quint32 id, int priority)
{
    Function *f = m_doc->function(id);
    if (f == nullptr)
        return;
    f->setPriority(priority);
    m_doc->setModified();
    emit functionsChanged();
}

/*********************************************************************
 * Scene folders
 *********************************************************************/

QStringList DtcCore::sceneFolders() const
{
    QStringList folders = m_folders;
    for (Function *f : m_doc->functions())
    {
        QString folder = f->path(true);
        if (f->isVisible() && folder.isEmpty() == false && folders.contains(folder) == false)
            folders.append(folder);
    }

    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(folders.begin(), folders.end(), collator);
    return folders;
}

bool DtcCore::addSceneFolder(const QString &name)
{
    QString folder = name.trimmed();
    if (folder.isEmpty() || sceneFolders().contains(folder))
        return false;
    m_folders.append(folder);
    m_doc->setModified();
    emit functionsChanged();
    return true;
}

bool DtcCore::renameSceneFolder(const QString &name, const QString &newName)
{
    QString folder = newName.trimmed();
    if (folder.isEmpty() || folder == name)
        return false;

    m_folders.removeAll(name);
    if (m_folders.contains(folder) == false)
        m_folders.append(folder);
    for (Function *f : m_doc->functions())
    {
        if (f->path(true) == name)
            f->setPath(folder);
    }
    m_doc->setModified();
    emit functionsChanged();
    return true;
}

void DtcCore::removeSceneFolder(const QString &name)
{
    m_folders.removeAll(name);
    for (Function *f : m_doc->functions())
    {
        if (f->path(true) == name)
            f->setPath(QString());
    }
    m_doc->setModified();
    emit functionsChanged();
}

void DtcCore::setFunctionFolder(const QVariantList &ids, const QString &folder)
{
    QString name = folder.trimmed();
    if (name.isEmpty() == false && m_folders.contains(name) == false)
        m_folders.append(name);
    for (const QVariant &id : ids)
    {
        Function *f = m_doc->function(id.toUInt());
        if (f != nullptr)
            f->setPath(name);
    }
    m_doc->setModified();
    emit functionsChanged();
}

void DtcCore::releaseOutput()
{
    // the special effects first: disarmed, and out on every interface
    // before anything else stops (nothing fires while the program closes)
    if (m_safety != nullptr)
        m_safety->disarmAndFlush(QStringLiteral("exit"));
    // (a fade of Stop all goes on below: what fades out ends)
    if (m_stopFade != nullptr && m_stopFade->isActive())
    {
        m_stopFade->stop();
        emit stopFadingChanged();
    }

    const bool live = m_doc->masterTimer()->runningFunctions() > 0 || m_programmer->hasValues() ||
                      m_patch->identified().isEmpty() == false || m_dmxInputs->live();
    // (nothing comes in any more)
    m_dmxInputs->clear();

    // the scenes (those faders hold up too), the playbacks and their flashes
    // stop, the programmer and the identify let their channels go (the FX of
    // the programmer too)
    m_playbacks->resetLive();
    m_zones->stopAll(true);
    m_doc->masterTimer()->stopAllFunctions();
    m_patch->stopIdentify();
    m_programmer->clear();
    feedBlind();
    if (live == false || m_doc->masterTimer()->isTicking() == false)
        return;

    // their fade outs end (a second at most), and the outputs send the stage
    // at rest for a few frames. (The universes write in their own threads
    // when the timer tells them; the events run while this waits, for what
    // the functions that stop signal)
    auto fading = [this]() {
        for (Universe *universe : m_doc->inputOutputMap()->universes())
            if (universe->hasFunctionFaders())
                return true;
        return false;
    };
    auto runFor = [](int ms, const std::function<bool()> &until) {
        QElapsedTimer waited;
        waited.start();
        while (waited.elapsed() < ms && (until == nullptr || until()))
        {
            QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents, 10);
            QThread::msleep(5);
        }
    };
    runFor(1000, fading);
    runFor(120, nullptr);
}

bool DtcCore::playsOnItsOwn(const Function *f)
{
    // (not the steps of a chaser, the tracks of a super scene: they stop
    // with it; one also started by a button or a playback stops too)
    return f->startedAsChild() == false || f->isStartedBy(FunctionParent::master()) ||
           f->isStartedBy(PlaybackManager::playbackParent());
}

QSet<quint32> DtcCore::keptByFaders() const
{
    // what the faders hold up, and what plays inside it, inside that...
    QSet<quint32> keep = m_surface->heldScenes();
    bool grew = keep.isEmpty() == false;
    while (grew)
    {
        QList<quint32> inside;
        for (Function *f : m_doc->functions())
        {
            if (f->stopped() || keep.contains(f->id()))
                continue;
            for (const quint32 parent : std::as_const(keep))
            {
                if (f->isStartedBy(FunctionParent(FunctionParent::Function, parent)))
                {
                    inside.append(f->id());
                    break;
                }
            }
        }
        for (const quint32 id : std::as_const(inside))
            keep.insert(id);
        grew = inside.isEmpty() == false;
    }
    return keep;
}

void DtcCore::stopAll()
{
    // (w2fix: every Stop all counts, the one at once too: what «Volver a lo
    // que sonaba» brings after its fade doesn't come after it)
    m_stopSerial++;
    // a second Stop all while the first one fades: at once (Esc twice).
    // What fades ends now, and what started meanwhile stops (not kept to
    // bring back: what the first one stopped still can be)
    if (m_stopFade->isActive())
    {
        qCInfo(lcDtc) << "Stop all again: at once";
        const QSet<quint32> keep = keptByFaders();
        for (Universe *universe : m_doc->inputOutputMap()->claimUniverses())
            universe->cutFadeOuts(keep);
        m_doc->inputOutputMap()->releaseUniverses(false);
        m_stopFade->stop();
        emit stopFadingChanged();
        if (m_safety != nullptr)
            m_safety->disarm(QStringLiteral("stopAll"));
        m_playbacks->resetLive();
        m_dmxInputs->setOn(false);
        stopFunctions();
        return;
    }

    qCInfo(lcDtc, "Stop all (%d functions playing, fade %d ms)", runningFunctions(), m_settings->stopAllFadeMs());
    // what plays can be brought back for some seconds (Ctrl+Z, the toast)
    m_recall->take(QStringLiteral("stopAll"), false);

    // the panic button disarms the special effects (at once, also with a fade)
    if (m_safety != nullptr)
        m_safety->disarm(QStringLiteral("stopAll"));

    // the flashes held on playbacks are let go (their levels stay)
    m_playbacks->resetLive();

    // with a fade (Options): the faders of the functions fade out from where
    // they are before anything stops (their stop, at the next tick, would cut
    // those without a fade out), and the functions stop with that fade. Not
    // what the faders of the SHOW hold up
    const int fade = m_settings->stopAllFadeMs();
    if (fade > 0)
    {
        const QSet<quint32> keep = keptByFaders();
        bool fading = m_dmxInputs->live();
        for (Universe *universe : m_doc->inputOutputMap()->claimUniverses())
        {
            universe->fadeOutFunctionFaders(uint(fade), keep);
            fading = fading || universe->hasFunctionFaders();
        }
        m_doc->inputOutputMap()->releaseUniverses(false);
        // (a function in beats would read the time as beats: its own fade out)
        for (Function *f : m_doc->functions())
        {
            if (f->stopped() || keep.contains(f->id()) || playsOnItsOwn(f) == false)
                continue;
            f->ignoreOwnFadeOuts();
            if (f->tempoType() != Function::Beats)
                f->setOverrideFadeOutSpeed(uint(fade));
        }
        if (fading)
        {
            m_stopFadeMs = fade;
            m_stopFade->start(fade);
            emit stopFadingChanged();
        }
    }
    m_dmxInputs->setOn(false, fade);
    stopFunctions();
}

void DtcCore::releaseGroups()
{
    qCInfo(lcDtc) << "Release groups";
    m_stopSerial++;
    // what they play can be brought back for some seconds
    m_recall->take(QStringLiteral("releaseGroups"), true);
    m_zones->stopAll();
}

bool DtcCore::stopFading() const
{
    return m_stopFade != nullptr && m_stopFade->isActive();
}

int DtcCore::stopFadeMs() const
{
    return m_stopFadeMs;
}

LiveRecall *DtcCore::recall() const
{
    return m_recall;
}

ShowFixtures *DtcCore::showFixtures() const
{
    return m_showFixtures;
}

void DtcCore::stopFunctions()
{
    m_zones->stopAll();

    // the scenes faders of the SHOW hold up go on: only their fader stops
    // them. Then each other one stops (what they play stops with them: their
    // steps, the tracks of a super scene, are their children; one also
    // started on its own, by a button or a playback, stops too)
    const QSet<quint32> held = m_surface->heldScenes();
    if (held.isEmpty() == false)
    {
        for (Function *f : m_doc->functions())
        {
            if (f->stopped() == false && playsOnItsOwn(f) && held.contains(f->id()) == false)
                f->stop(FunctionParent::master());
        }
        return;
    }

    m_doc->masterTimer()->stopAllFunctions();
    // the FX of the programmer are live edits, not a playback: they go on
    m_programmer->restartFx();
}

/*********************************************************************
 * Show files
 *********************************************************************/

void DtcCore::clearShow(bool restart)
{
    // the special effects disarmed and out on every interface while the
    // frames still go (the timer stops below, the universes may go)
    if (m_safety != nullptr)
        m_safety->disarmAndFlush(QStringLiteral("show"));
    // (a fade of Stop all: the universes start again empty)
    if (m_stopFade->isActive())
    {
        m_stopFade->stop();
        emit stopFadingChanged();
    }

    m_zones->clear();
    m_playbacks->clear();
    m_cuelists->clear();
    m_surface->clear();
    m_mapping->clear();
    m_patch->clearSelections();
    m_patch->clearPlan();
    m_stage->clear();
    m_palettes->clear();
    SceneTaps::clear();
    m_folders.clear();
    m_foreignSections.clear();
    m_qlcCueListCount = 0;
    m_doc->masterTimer()->stop();
    // (nothing starts nor stops any more: the messages of its scenes)
    m_messages->clear();
    m_dmxInputs->clear();
    m_clearing = true;
    m_doc->clearContents();
    m_clearing = false;
    // the definitions the show brought over those of the library: the
    // library's again (Parte 2 · 1), now that no fixture uses them
    m_showFixtures->restoreOverlays();
    m_doc->inputOutputMap()->resetUniverses();
    // (resetUniverses sets the grand master back to intensity only)
    slotGrandMasterModeChanged();
    // the files of a new show aren't relative to the folder of the last one
    m_doc->setWorkspacePath(QString());
    m_doc->resetModified();
    if (restart)
    {
        m_doc->inputOutputMap()->startUniverses();
        m_doc->masterTimer()->start();
    }
    // (Parte 2 · 3a: no version open, nothing newer to say)
    setVersionOrigin(ShowVersions::Origin());
    clearNewerShow();
    clearSaveConfirmation();
    setFileName(QString());
    // the recovery copy of the show that goes (saved or left, as the user said)
    if (m_recoveryFile.isEmpty() == false)
    {
        removeRecovery(m_recoveryFile);
        m_recoveryFile.clear();
    }
    // this show was never autosaved
    if (m_lastAutosave.isEmpty() == false)
    {
        m_lastAutosave.clear();
        emit lastAutosaveChanged();
    }
    if (m_missingFiles.isEmpty() == false)
    {
        m_missingFiles.clear();
        emit missingFilesChanged();
    }
    // Parte 2 · 6: nothing of the check of the show that went (its marks,
    // what was hidden, its notice)
    if (m_check != nullptr)
        m_check->clear();
    // (Parte 2 · 5: nor the autosave or version failures of the health
    // pilot; its history stays: it is of the computer)
    if (m_health != nullptr)
        m_health->showCleared();
}

void DtcCore::newShow()
{
    qCInfo(lcDtc) << "new show";
    // (Parte 2 · 2, w2a: a crash from here on offers nothing of the show before)
    m_liveSnapshot->invalidate(QString());
    // (w2b: no show being opened any more)
    m_startup->clearOpening();
    clearShow();
    emit functionsChanged();
    emit modifiedChanged();
}

/** The highest "paletteId" in $value (maps and lists of maps), -1 for none */
static int highestPaletteId(const QVariant &value)
{
    int highest = -1;
    if (value.typeId() == QMetaType::QVariantMap)
    {
        const QVariantMap map = value.toMap();
        for (auto it = map.cbegin(); it != map.cend(); ++it)
            highest = qMax(highest, it.key() == QLatin1String("paletteId") ? it.value().toInt()
                                                                            : highestPaletteId(it.value()));
    }
    else if (value.typeId() == QMetaType::QVariantList)
    {
        for (const QVariant &v : value.toList())
            highest = qMax(highest, highestPaletteId(v));
    }
    return highest;
}

bool DtcCore::openShow(const QUrl &url)
{
    QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    if (path.isEmpty())
        return false;
    // Parte 2 · 3a: a previous version opens as one, however it is opened
    // (Abrir, the Explorer, the command line, the start-up show): never with
    // a file name, never in the recent shows, never with versions of its own
    if (ShowVersions::isVersionFile(path))
        return openVersion(url.isLocalFile() ? url : QUrl::fromLocalFile(path));
    return loadShow(path, path);
}

bool DtcCore::loadShow(const QString &path, const QString &show, const ShowVersions::Origin &asVersion)
{
    // Parte 2 · 3a: the version it is (an untitled recovery copy of a
    // version open says so in the file beside it, when that isn't stale)
    ShowVersions::Origin version = asVersion;
    if (version.isValid() == false && show.isEmpty() && SessionGuard::isRecoveryCopyFile(path))
        version = ShowVersions::readRecoverySidecar(path);

    // the session log: how the opening went, and how long it took
    QElapsedTimer openClock;
    openClock.start();
    const char *openFailure = "unreadable";
    // (English, as all of the log: never the message of the screen, in the
    // language of the program; the path as it is, accents too)
    QString openDetail;
    qCInfo(lcDtc).noquote() << "opening" << path;
    const auto openTold = qScopeGuard([&]() {
        if (openFailure == nullptr)
            qCInfo(lcDtc, "opened in %lld ms: %d fixtures, %d universes, %d functions", qint64(openClock.elapsed()),
                   int(m_doc->fixtures().count()), int(m_doc->inputOutputMap()->universesCount()),
                   int(m_doc->functions().count()));
        else
            qCWarning(lcDtc).noquote().nospace() << "not opened (" << openFailure << "): " << path
                                                 << (openDetail.isEmpty() ? QString() : " (" + openDetail + ")");
    });
    // Parte 2 · 2 (w2b): the session says it opens this file until 10 s
    // after it opened, at once when it didn't (a crash meanwhile: the next
    // start doesn't open it by itself)
    m_startup->openingStarted(path, show);
    const auto openingMarker = qScopeGuard([&]() { m_startup->openingEnded(openFailure == nullptr); });

    QXmlStreamReader *reader = QLCFile::getXMLReader(path);
    if (reader == nullptr || reader->device() == nullptr || reader->hasError())
    {
        setLastError(tr("Unable to read %1").arg(path));
        return false;
    }

    while (!reader->atEnd())
    {
        if (reader->readNext() == QXmlStreamReader::DTD)
            break;
    }

    // (a file cut right after its header has no workspace: the show that is
    // open stays, like for any file that isn't a show)
    if (reader->hasError() || reader->dtdName() != KXMLDTCWorkspace ||
        reader->readNextStartElement() == false || reader->name() != KXMLDTCWorkspace)
    {
        QLCFile::releaseXMLReader(reader);
        setLastError(tr("%1 is not a show file").arg(path));
        openFailure = "not a show file";
        return false;
    }
    // (Parte 2 · 3a: the format it was saved in, on its root element)
    const QXmlStreamAttributes rootAttributes = reader->attributes();
    // (w3fix: a recovery copy, put aside or not, carries what its session
    // said of a newer show)
    const bool recoveryCopy = isRecoveryCopy(path) || SessionGuard::isRecoveryCopyFile(path);

    // (the recovery copy opened as a file stays: it is the show now)
    if (m_recoveryFile == path)
        m_recoveryFile.clear();
    // (Parte 2 · 2, w2a: before anything goes, a snapshot where nothing
    // plays, of this show: a crash while it opens never offers to bring back
    // what the show before played)
    m_liveSnapshot->invalidate(show);
    // (the timer stays stopped: the universes are empty until it's loaded)
    clearShow(false);
    // local resources (audio, video...) are relative to the show file (of a
    // version: to its show's, Parte 2 · 3a, so are the .qxf beside it)
    m_doc->setWorkspacePath(QFileInfo(version.isValid() ? version.show : show.isEmpty() ? path : show).absolutePath());
    // who saved it: its root's format here, its Creator as it is read
    m_loadedCreator = ShowVersions::Creator();
    m_loadedCreator.found = true;
    // (Parte 2 · 6: whether it has our section, as it is read)
    m_loadedDtcSection = false;
    {
        bool known = false;
        const int format = rootAttributes.value(KXMLDTCFormat).toInt(&known);
        if (known && format >= 1)
            m_loadedCreator.format = format;
        const int safety = rootAttributes.value(KXMLDTCSafetyFormat).toInt(&known);
        if (known && safety >= 1)
            m_loadedCreator.safetyFormat = safety;
    }
    // the fixture definitions it carries (and the .qxf beside it) in the
    // library of this session before its fixtures are read: they find the
    // version the show was programmed with (Parte 2 · 1)
    m_showFixtures->prepare(path, m_doc->workspacePath());

    // the patch tells its fixtures and groups once, when all of the show is
    // loaded (Doc, the plan, the numbers and the order of the groups each
    // told them, and the UI made its lists and plans again for each)
    m_patch->beginLoading();
    const auto patchLoaded = qScopeGuard([this]() { m_patch->endLoading(); });

    // loading replaces the universes with the ones of the show: the new ones
    // must be started, or nothing reaches the outputs
    loadWorkspace(*reader);
    // a damaged file (an XML error halfway, a truncated file) stops the
    // loading there without a word: what came after it is missing
    const bool damaged = reader->hasError();
    const QString damage = damaged ? tr("line %1: %2").arg(reader->lineNumber()).arg(reader->errorString())
                                   : QString();
    // (the same for the log, in English: the reader's own text is)
    if (damaged)
        openDetail = QStringLiteral("line %1: %2").arg(reader->lineNumber()).arg(reader->errorString());
    QLCFile::releaseXMLReader(reader);
    // (Parte 2 · 1, w1fix) its stand-ins whose definition the library has
    // under another name (« (GDTF)» added or taken away) get it now, before
    // the first frame: not later, at some change of the library
    m_showFixtures->resolveStandIns();
    // the protected special effects of the show decided (what it says
    // nothing of, by its kind) and in its universes before their first frame
    m_patch->settleProtection();
    // its parked channels too (checked against its fixtures, said once open)
    m_safety->afterLoad();
    m_safety->push();
    m_doc->inputOutputMap()->startUniverses();
    m_doc->masterTimer()->start();
    // (barra de pestañas · ola 3) a mapping «Página del SHOW» naming a page
    // the show hasn't got (or got a new ID for) names none from now on
    m_mapping->settleShowPages(m_surface->pagesMadeAtLoad());
    // (Parte 2 · 4: a controller found by its UID on a port whose name
    // changed: its mappings follow its new name; the show changed)
    const int adopted = m_mapping->adoptRenamedDevices();
    // the controllers were patched again: their LEDs get ready again
    m_mapping->initControllers();

    // Parte 2 · 4: its MIDI controllers that aren't connected wait for their
    // ports, said once with the other messages of the opening; the notice of
    // «Revisar el montaje», when it is on, lists those with mappings instead
    // (it says more): the message has the others
    QMetaObject::invokeMethod(m_mapping, "tellWaitingDevices", Qt::QueuedConnection);

    // what names something that isn't there (a damaged or edited file) lets
    // it go, as when it is deleted: a function made later gets its ID. A
    // jump to a missing function jumps nowhere; the cues that name a missing
    // palette keep plain values (the palette IDs the SHOW and the mappings
    // name stay taken), an action of a cue on a missing function does nothing
    for (Function *f : m_doc->functions())
    {
        if (f->jumpTo() >= 0 && m_doc->function(quint32(f->jumpTo())) == nullptr)
            f->setJumpTo(Function::jumpNone());
    }
    m_palettes->afterLoad(qMax(highestPaletteId(m_surface->pages()), highestPaletteId(m_mapping->mappings())));
    // the cue lists of a QLC+ show, that can become cuelists ("Opened..." says so)
    for (const QlcExchange::Candidate &candidate : QlcExchange::candidates(m_doc, virtualConsole()))
        m_qlcCueListCount += candidate.kind == QLatin1String("vcCueList") ? 1 : 0;
    m_cuelists->afterLoad();

    // give every fixture a spot in the 2D plan (shows from QLC+ may have none).
    // Parte 2 · 6: fixtures sharing one spot keep it, but in a show of QLC+
    // (without our section: often all on one spot); which ones it placed,
    // for the check of the setup. (w6fix: a show of ours cut before its
    // section, damaged, is still ours: its Creator comes first in the file;
    // a show saved again by QLC+ has its Creator and no section)
    const bool ours = m_loadedDtcSection || m_loadedCreator.name == QLatin1String(APPNAME);
    const QList<quint32> autoPlaced = m_patch->autoLayoutPlaced(false, ours == false);
    m_palettes->settleAims();
    // BPM, tap tempo and beat-following scenes need a beat generator:
    // shows coming from QLC+ often have it disabled
    if (m_doc->inputOutputMap()->beatGeneratorType() == InputOutputMap::Disabled)
        m_doc->inputOutputMap()->setBeatGeneratorType(InputOutputMap::Internal);
    if (m_doc->inputOutputMap()->bpmNumber() < 20)
        m_doc->inputOutputMap()->setBpmNumber(120);

    if (damaged)
    {
        openFailure = "damaged: only part of it loaded";
        checkFiles();
        // (Parte 2 · 6: what will go wrong with it on stage, at once)
        m_check->afterLoad(autoPlaced, path);
        m_showFixtures->afterLoad();
        // what could be read stays, as an untitled show: nothing (autosave,
        // Save) writes the part over the whole file
        setFileName(QString());
        m_doc->setModified();
        setLastError(tr("%1 is damaged (%2): only part of it was loaded. Save it under another name to keep this part.")
                     .arg(QFileInfo(path).fileName(), damage));
        // (Parte 2 · 3a: who saved what could be read, said too; w3fix: a
        // recovery copy, what its session said)
        evaluateNewerShow(path);
        if (recoveryCopy)
            carryNewerShow(rootAttributes);
        emit functionsChanged();
        emit modifiedChanged();
        return false;
    }

    checkFiles();
    // Parte 2 · 6: what will go wrong with it on stage, at once (its notice
    // once it has settled)
    m_check->afterLoad(autoPlaced, path);
    // its fixtures without their definition (stand-ins), said once it is open
    m_showFixtures->afterLoad();
    // (Parte 2 · 3a: a version: untitled, with its title, its show's file
    // never written by the autosave nor by Save)
    if (version.isValid())
    {
        setVersionOrigin(version);
        qCInfo(lcDtc).noquote() << "version opened:" << QFileInfo(path).absoluteFilePath() << "(of"
                                << QFileInfo(version.show).absoluteFilePath() + ")";
    }
    setFileName(show);
    m_doc->resetModified();
    // (Parte 2 · 4: its mappings moved to a controller's new name: saved, the
    // show keeps them so)
    if (adopted > 0)
        m_doc->setModified();
    if (show.isEmpty() == false && isRecoveryCopy(show) == false && ShowVersions::isVersionFile(show) == false)
        m_settings->addRecentShow(show);
    // (Parte 2 · 3a: a show of a newer version of the program: the bars.
    // w3fix: a recovery copy is written by this program: what its session
    // said of a newer show is carried on its root, said again)
    evaluateNewerShow(path);
    if (recoveryCopy)
        carryNewerShow(rootAttributes);
    openFailure = nullptr;
    emit functionsChanged();
    emit modifiedChanged();
    // («Visualizador 3D»: linked, the show opened goes to it too)
    if (m_visualizer != nullptr)
        m_visualizer->showOpened();
    return true;
}

QStringList DtcCore::importParts(const QString &path, const QStringList &parts, Doc *other,
                                 const QHash<quint32, quint32> &functions, const QHash<quint32, quint32> &fixtures,
                                 const QSet<quint32> &groups)
{
    QHash<int, QString> zones;
    const QHash<QString, QByteArray> sections = ShowParts::read(path, &zones);
    ShowParts::Ids ids;

    // what came with them, else what has the same name here (of its type first)
    QHash<QPair<int, QString>, int> typed;
    QHash<QString, int> named;
    for (const Function *f : m_doc->functions())
    {
        if (f->isVisible() == false)
            continue;
        typed.insert({ f->type(), f->name() }, int(f->id()));
        named.insert(f->name(), int(f->id()));
    }
    for (const Function *f : other->functions())
    {
        const int id = int(f->id());
        if (functions.contains(f->id()))
        {
            ids.functions.insert(id, int(functions.value(f->id())));
            ids.copied.insert(id);
        }
        else if (f->isVisible() && named.contains(f->name()))
        {
            ids.functions.insert(id, typed.value({ f->type(), f->name() }, named.value(f->name())));
        }
    }
    QList<quint32> all;
    for (const Fixture *f : other->fixtures())
        all.append(f->id());
    const QHash<quint32, quint32> matches = EffectExchange::matchFixtures(m_doc, other, all, fixtures);
    for (auto it = matches.cbegin(); it != matches.cend(); ++it)
    {
        ids.fixtures.insert(int(it.key()), int(it.value()));
        if (other->fixture(it.key())->typeKey() == m_doc->fixture(it.value())->typeKey())
            ids.sameType.insert(int(it.key()));
    }
    for (const FixtureGroup *source : other->fixtureGroups())
    {
        // (its copy, before one of this show with its name)
        for (const FixtureGroup *group : m_doc->fixtureGroups())
        {
            if (group->name() == source->name() &&
                (groups.contains(group->id()) || ids.groups.contains(int(source->id())) == false))
                ids.groups.insert(int(source->id()), int(group->id()));
        }
    }
    for (auto it = zones.cbegin(); it != zones.cend(); ++it)
    {
        for (int i = m_zones->count() - 1; i >= 0; i--)
        {
            if (m_zones->zone(i)->name() == it.value())
                ids.zones.insert(it.key(), int(m_zones->zone(i)->id()));
        }
    }
    // a palette of the same class and name is the one here
    QHash<QPair<QString, QString>, int> palettes;
    for (const QVariant &v : m_palettes->palettes())
    {
        const QVariantMap p = v.toMap();
        palettes.insert({ p.value("type").toString(), p.value("name").toString() }, p.value("id").toInt());
    }
    QXmlStreamReader reader(sections.value(KXMLDTCPalettes));
    reader.readNextStartElement();
    while (reader.readNextStartElement())
    {
        const QXmlStreamAttributes attrs = reader.attributes();
        const QPair<QString, QString> key(attrs.value("Type").toString(), attrs.value("Name").toString());
        const int id = attrs.value("ID").toInt();
        if (palettes.contains(key))
        {
            ids.palettes.insert(id, palettes.value(key));
        }
        else if (parts.contains(QLatin1String("palettes")) && reader.name() == QLatin1String("Palette"))
        {
            ids.palettes.insert(id, id + m_palettes->lastId());
            ids.newPalettes.insert(id);
        }
        reader.skipCurrentElement();
    }
    const int pages = m_playbacks->isEmpty() ? 0 : m_playbacks->pageCount();
    if (parts.contains(QLatin1String("playbacks")))
        ids.firstPlaybackPage = pages;
    if (parts.contains(QLatin1String("surface")))
        ids.surfaceShift = m_surface->lastId();

    // each one after what it names
    auto add = [&](const QString &name, const auto &load) {
        const QByteArray part = ShowParts::translated(sections.value(name), ids);
        QXmlStreamReader reader(part);
        if (reader.readNextStartElement())
            load(reader);
    };
    QStringList done;
    if (parts.contains(QLatin1String("palettes")))
    {
        const int before = int(m_palettes->palettes().count());
        add(KXMLDTCPalettes, [this](QXmlStreamReader &r) { m_palettes->loadXML(r, true); });
        done.append(tr("%n palette(s)", "", int(m_palettes->palettes().count()) - before));
    }
    if (parts.contains(QLatin1String("playbacks")))
    {
        add(KXMLDTCPlaybacks, [this](QXmlStreamReader &r) { m_playbacks->loadXML(r, true); });
        done.append(tr("%n playback page(s)", "", m_playbacks->isEmpty() ? 0 : m_playbacks->pageCount() - pages));
    }
    if (parts.contains(QLatin1String("surface")))
    {
        const int before = m_surface->pageCount();
        add(KXMLDTCSurface, [this](QXmlStreamReader &r) { m_surface->loadXML(r, true); });
        m_surface->forgetHistory();
        done.append(tr("%n SHOW page(s)", "", m_surface->pageCount() - before));
    }
    if (parts.contains(QLatin1String("mappings")))
    {
        const int before = int(m_mapping->mappings().count());
        add(KXMLDTCMappings, [this](QXmlStreamReader &r) { m_mapping->loadXML(r, true); });
        const int added = int(m_mapping->mappings().count()) - before;
        done.append(tr("%n mapping(s)", "", added));
        const int left = int(sections.value(KXMLDTCMappings).count("<Mapping ")) - added;
        if (left > 0)
            done.append(tr("%n mapping(s) left out, on controls this show already uses", "", left));
    }
    if (ids.missing > 0)
        done.append(tr("%n thing(s) they use not found in this show", "", ids.missing));
    return done;
}

QString DtcCore::importFromShow(const QUrl &url, bool patch, bool scenes, const QStringList &parts)
{
    QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    QList<EffectExchange::ShowZone> zones;
    QString error;
    QHash<quint32, QXmlStreamAttributes> plan;
    // (the fixture types it carries that the library lacks come with it,
    // and the .qxf beside it: this show carries them from now on)
    const qsizetype definitions = m_doc->fixtureDefCache()->defs().count();
    // (Parte 2 · 3a: a previous version can be that show; one saved by a
    // newer version of the program may lack something: said)
    QString newer;
    // (w3fix: newer also without a version in its Creator)
    bool isNewer = false;
    // (Parte 2 · 6, w6fix: of this program or of QLC+, for the plan of its
    // fixtures: a show of QLC+ often has them all on one spot)
    bool ours = false;
    Doc *other = EffectExchange::loadShow(m_doc, path, &zones, &error, nullptr, &plan, &newer, &isNewer, &ours);
    if (other == nullptr)
    {
        setLastError(error);
        return QString();
    }
    const int newTypes = int(qMax(qsizetype(0), m_doc->fixtureDefCache()->defs().count() - definitions));

    QStringList done;
    // the patch first: the scenes then go on the copies of their fixtures
    // (not on fixtures of this show at the same address)
    QHash<quint32, quint32> copies;
    QSet<quint32> groups;
    if (patch)
    {
        const QList<FixtureGroup *> before = m_doc->fixtureGroups();
        done.append(tr("%n fixture(s)", "", m_patch->importFixtures(other, &copies, ours)));
        // their icons and the protected special effects go with them (a CO2
        // protected by hand there is one here too), before any of their
        // scenes can play
        m_patch->importPlanSettings(copies, plan);
        // (nothing to undo of it, nor of what was before)
        m_patchHistory->forget();
        for (FixtureGroup *group : m_doc->fixtureGroups())
            if (before.contains(group) == false)
                groups.insert(group->id());
    }

    QHash<quint32, quint32> functionMap;
    if (scenes)
    {
        // what can be played: the hidden channels of steps come with their steps
        QList<quint32> roots;
        for (Function *f : other->functions())
        {
            if (f->isVisible() == false)
                continue;
            switch (f->type())
            {
            case Function::SceneType: case Function::ChaserType: case Function::SequenceType:
            case Function::EFXType: case Function::RGBMatrixType: case Function::CollectionType:
            case Function::CurveFXType:
            case Function::FXSceneType:
            case Function::CuelistType:
                roots.append(f->id());
                break;
            default:
                break;
            }
        }

        int missing = 0;
        QHash<quint32, quint32> used;
        functionMap = EffectExchange::importFunctions(m_doc, other, roots, &missing, copies, &used);
        // (the palettes of their values go where they went)
        copies.insert(used);
        int imported = 0;
        for (quint32 fid : std::as_const(roots))
            imported += functionMap.contains(fid) ? 1 : 0;

        // their groups: into the group of the same name, or a new one
        for (const EffectExchange::ShowZone &source : std::as_const(zones))
        {
            QList<quint32> ids;
            for (quint32 fid : source.functions)
                if (functionMap.contains(fid))
                    ids.append(functionMap.value(fid));
            if (ids.isEmpty())
                continue;

            Zone *zone = nullptr;
            for (int i = 0; i < m_zones->count() && zone == nullptr; i++)
                if (m_zones->zone(i)->name() == source.name)
                    zone = m_zones->zone(i);
            if (zone == nullptr)
            {
                zone = m_zones->addZone(source.name);
                if (QColor(source.color).isValid())
                    zone->setColor(QColor(source.color));
                zone->setExclusive(source.exclusive);
                // DMX Total Control: a group made for them takes its crossfade
                // and master too (one of this show keeps its own)
                if (source.hasFade)
                    zone->setFadeTime(source.fade);
                if (source.hasMaster)
                    zone->setMaster(source.master);
            }
            for (quint32 fid : source.functions)
            {
                if (functionMap.contains(fid) == false)
                    continue;
                const quint32 id = functionMap.value(fid);
                zone->addFunction(id);
                // DMX Total Control: with its options there (the live size,
                // phase and speed of an FX, the release, the flash...)
                const QVariantMap options = source.options.value(fid);
                for (auto it = options.cbegin(); it != options.cend(); ++it)
                    zone->setOption(id, it.key(), it.value());
            }
        }

        done.append(tr("%n scene(s)", "", imported));
        if (missing > 0)
            done.append(tr("%n fixture(s) not found in this show", "", missing));
    }
    if (parts.isEmpty() == false)
        done.append(importParts(path, parts, other, functionMap, copies, groups));
    if (newTypes > 0)
        done.append(tr("%n fixture type(s) that weren't in your library", "", newTypes));
    if (newer.isEmpty() == false)
        done.append(tr("saved with a newer version (%1): something may be missing").arg(newer));
    else if (isNewer)
        done.append(tr("saved with a newer version: something may be missing"));
    delete other;

    m_doc->setModified();
    emit functionsChanged();
    emit modifiedChanged();
    return tr("Imported: %1").arg(done.join(", "));
}

void DtcCore::loadWorkspace(QXmlStreamReader &reader)
{
    // (loadShow found the Workspace node)
    while (reader.readNextStartElement())
    {
        if (reader.name() == KXMLQLCEngine)
        {
            m_doc->loadXML(reader);
        }
        else if (reader.name() == KXMLDTCSection)
        {
            // (Parte 2 · 6: a show of this program, not one of QLC+)
            m_loadedDtcSection = true;
            loadSection(reader);
        }
        else if (reader.name() == KXMLQLCCreator)
        {
            // (each save writes its own. Parte 2 · 3a: who saved it is read,
            // a newer DMX Total Control is said)
            while (reader.readNextStartElement())
            {
                if (reader.name() == KXMLQLCCreatorName)
                    m_loadedCreator.name = reader.readElementText().trimmed();
                else if (reader.name() == KXMLQLCCreatorVersion)
                    m_loadedCreator.version = reader.readElementText().trimmed();
                else
                    reader.skipCurrentElement();
            }
        }
        else
        {
            // the QLC+ UI sections (Virtual Console, Simple Desk...): not used
            // here, kept as they are so that saving gives them back to QLC+
            qDebug() << "Keeping workspace section" << reader.name().toString();
            QByteArray section = QlcExchange::copyElement(reader);
            if (reader.hasError() == false)
                m_foreignSections.append(section);
        }
    }
}

QByteArray DtcCore::virtualConsole() const
{
    for (const QByteArray &section : m_foreignSections)
    {
        QXmlStreamReader reader(section);
        if (reader.readNextStartElement() && reader.name() == QLatin1String("VirtualConsole"))
            return section;
    }
    return QByteArray();
}

void DtcCore::loadSection(QXmlStreamReader &reader)
{
    while (reader.readNextStartElement())
    {
        if (reader.name() == KXMLDTCZones)
            m_zones->loadXML(reader);
        else if (reader.name() == KXMLDTCPlaybacks)
            m_playbacks->loadXML(reader);
        else if (reader.name() == KXMLDTCSurface)
            m_surface->loadXML(reader);
        else if (reader.name() == KXMLDTCMappings)
            m_mapping->loadXML(reader);
        else if (reader.name() == KXMLDTCSceneMessages)
            m_messages->loadXML(reader);
        else if (reader.name() == KXMLDTCDmxInputs)
            m_dmxInputs->loadXML(reader);
        else if (reader.name() == KXMLDTCStageItems)
            m_stage->loadXML(reader);
        else if (reader.name() == KXMLDTCPalettes)
            m_palettes->loadXML(reader);
        else if (reader.name() == KXMLDTCSelections || reader.name() == KXMLDTCPlan ||
                 reader.name() == KXMLDTCNumbers || reader.name() == KXMLDTCGroupOrder)
            m_patch->loadXML(reader);
        // the parked channels
        else if (reader.name() == KXMLDTCSafety)
            m_safety->loadXML(reader);
        // (Parte 2 · 6: the problems marked «Está bien así»)
        else if (reader.name() == KXMLDTCSetupCheck)
            m_check->loadXML(reader);
        else if (reader.name() == KXMLDTCFolders)
        {
            while (reader.readNextStartElement())
            {
                QString name = reader.attributes().value("Name").toString();
                if (reader.name() == KXMLDTCFolder && name.isEmpty() == false && m_folders.contains(name) == false)
                    m_folders.append(name);
                reader.skipCurrentElement();
            }
        }
        else
            reader.skipCurrentElement();
    }
}

struct DtcCore::QlcCopy
{
    /** the cuelists left out of the Engine */
    QSet<quint32> replaced;
    /** writes the QLC+ functions that take their place */
    std::function<void(QXmlStreamWriter *)> writeFunctions;
    /** the Cue Lists of the Virtual Console that play them */
    QList<QlcExchange::VcCueList> widgets;
};

/** Why the last writeWorkspace() (or the autosave) failed, for the session
 *  log: English (the message of the screen is in the language of the
 *  program) */
static QString s_writeFailure;

/** $what (English) with the error of $file: its number, and the system's
 *  own text (in the language of Windows: the number says it in any) */
static QString writeFailureText(const QFileDevice &file, const char *what)
{
    return QStringLiteral("%1, file error %2: %3").arg(QLatin1String(what)).arg(int(file.error())).arg(file.errorString());
}

QByteArray DtcCore::workspaceBytes(const QlcCopy *copy, bool recoveryCopy)
{
    // (Parte 2 · 3a: serialized once into memory; writeShowFile puts it on
    // the disk, the versions compare it with the file it replaces)
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    QXmlStreamWriter doc(&buffer);
    doc.setAutoFormatting(true);
    doc.setAutoFormattingIndent(1);

    doc.writeStartDocument();
    doc.writeDTD(QString("<!DOCTYPE %1>").arg(KXMLDTCWorkspace));

    doc.writeStartElement(KXMLDTCWorkspace);
    doc.writeAttribute("xmlns", QString("%1%2").arg(KXMLQLCplusNamespace, KXMLDTCWorkspace));
    // (QLC+ opens a copy for it on the Virtual Console, with its Cue Lists)
    if (copy != nullptr && copy->widgets.isEmpty() == false)
        doc.writeAttribute("CurrentWindow", "VirtualConsole");
    // Parte 2 · 3a: the format of the file (the rule to raise it: see
    // KShowFormat). On the root: an older DMX Total Control knows before it
    // loads, QLC+ only reads CurrentWindow here (the copy for it too)
    doc.writeAttribute(KXMLDTCFormat, QString::number(KShowFormat));
    doc.writeAttribute(KXMLDTCSafetyFormat, QString::number(KShowSafetyFormat));
    // (w3fix) a recovery copy: what this session says of a newer show, so
    // that recovered after a crash it says it again (the bars, the danger
    // bar). Never in a show a Save writes, nor in the copy for QLC+
    if (recoveryCopy && copy == nullptr)
    {
        if (m_newerShow.isEmpty() == false)
            doc.writeAttribute(KXMLDTCNewerShow, m_newerShow);
        if (m_newerShow.isEmpty() == false || m_newerShowSafety)
        {
            if (m_newerShowVersion.isEmpty() == false)
                doc.writeAttribute(KXMLDTCNewerVersion, m_newerShowVersion);
            if (m_newerShowFile.isEmpty() == false)
                doc.writeAttribute(KXMLDTCNewerFile, m_newerShowFile);
        }
        if (m_newerShowSafety)
            doc.writeAttribute(KXMLDTCNewerSafety, QStringLiteral("1"));
        if (m_newerShowSafety && m_newerShowSafetyDropped)
        {
            doc.writeAttribute(KXMLDTCNewerSafetyDropped, QStringLiteral("1"));
            doc.writeAttribute(KXMLDTCNewerSafetyKeptIn, m_newerShowSafetyKeptIn);
        }
    }

    doc.writeStartElement(KXMLQLCCreator);
    doc.writeTextElement(KXMLQLCCreatorName, APPNAME);
    doc.writeTextElement(KXMLQLCCreatorVersion, APPVERSION);
    doc.writeTextElement(KXMLQLCCreatorAuthor, QLCFile::currentUserName());
    doc.writeEndElement();

    if (copy == nullptr)
    {
        m_doc->saveXML(&doc);
    }
    else
    {
        // the Engine of the show, with the steps in place of the cuelists
        QByteArray engine;
        QXmlStreamWriter buffer(&engine);
        m_doc->saveXML(&buffer);
        QXmlStreamReader reader(engine);
        reader.readNextStartElement();
        QlcExchange::writeEngine(reader, doc, copy->replaced, copy->writeFunctions);
    }

    // the sections of QLC+ (Virtual Console, Simple Desk...) of the show opened
    const QList<QByteArray> sections = copy != nullptr ? qlcSections(*copy) : m_foreignSections;
    for (const QByteArray &section : sections)
    {
        QXmlStreamReader reader(section);
        while (reader.atEnd() == false && reader.hasError() == false)
        {
            reader.readNext();
            QlcExchange::copyToken(reader, doc);
        }
    }

    doc.writeStartElement(KXMLDTCSection);
    m_zones->saveXML(&doc);
    m_playbacks->saveXML(&doc);
    m_surface->saveXML(&doc);
    m_mapping->saveXML(&doc);
    m_messages->saveXML(&doc);
    m_dmxInputs->saveXML(&doc);
    m_stage->saveXML(&doc);
    m_patch->saveXML(&doc);
    m_palettes->saveXML(&doc);
    m_safety->saveXML(&doc);
    // the scenes keep their folder (the function path); this list keeps the empty ones
    const QStringList folders = sceneFolders();
    if (folders.isEmpty() == false)
    {
        doc.writeStartElement(KXMLDTCFolders);
        for (const QString &folder : folders)
        {
            doc.writeStartElement(KXMLDTCFolder);
            doc.writeAttribute("Name", folder);
            doc.writeEndElement();
        }
        doc.writeEndElement();
    }
    // the definitions of its fixture types (Parte 2 · 1): the show opens with
    // them on any computer (QLC+ skips our section)
    m_showFixtures->writeXML(&doc);
    // (Parte 2 · 6: the problems marked «Está bien así»)
    m_check->saveXML(&doc);
    doc.writeEndElement();

    doc.writeEndElement(); // Workspace
    doc.writeEndDocument();

    if (doc.hasError())
        return QByteArray();
    return bytes;
}

bool DtcCore::writeShowFile(const QString &path, const QByteArray &bytes)
{
    // written aside, and put in place of the show only when all of it was
    // written (a full disk, a drive gone: the show stays as it was)
    s_writeFailure.clear();
    if (bytes.isEmpty())
    {
        s_writeFailure = QStringLiteral("the show could not be made into its file");
        setLastError(tr("Unable to write %1 (%2)").arg(path, s_writeFailure));
        return false;
    }
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly) == false)
    {
        s_writeFailure = writeFailureText(file, "could not open it for writing");
        setLastError(tr("Unable to write %1 (%2)").arg(path, file.errorString()));
        return false;
    }
    if (file.write(bytes) != bytes.size() || file.error() != QFileDevice::NoError)
    {
        QString error = file.errorString();
        s_writeFailure = writeFailureText(file, "could not write all of it");
        file.cancelWriting();
        setLastError(tr("Unable to write %1 (%2)").arg(path, error));
        return false;
    }
    // (in place of the show at once: never a moment without it)
    if (file.commit() == false)
    {
        s_writeFailure = writeFailureText(file, "could not put it in place of the old file");
        setLastError(tr("Unable to overwrite %1 (%2)").arg(path, file.errorString()));
        return false;
    }
    return true;
}

bool DtcCore::saveShow(const QUrl &url)
{
    QString path = m_fileName;
    if (url.isEmpty() == false)
        path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    return saveShowTo(path, false);
}

/* The name «EDC (1.2.0).qxw» beside $path (this program's version), not taken */
static QString olderVersionName(const QString &path)
{
    const QList<int> numbers = UpdateChecker::parseVersion(QStringLiteral(APPVERSION));
    QStringList parts;
    for (int number : numbers)
        parts.append(QString::number(number));
    const QFileInfo info(path);
    const QString base = info.completeBaseName() + QStringLiteral(" (") + parts.join(QLatin1Char('.')) + QLatin1Char(')');
    const QDir dir(info.absolutePath());
    QString proposed = dir.filePath(base + KExtWorkspace);
    for (int n = 2; QFileInfo::exists(proposed) && n < 100; n++)
        proposed = dir.filePath(base + QStringLiteral(" (") + QString::number(n) + QLatin1Char(')') + KExtWorkspace);
    return proposed;
}

bool DtcCore::saveShowTo(QString path, bool restore)
{
    clearSaveConfirmation();
    if (path.isEmpty())
    {
        setLastError(tr("No file name given"));
        return false;
    }
    if (path.endsWith(KExtWorkspace, Qt::CaseInsensitive) == false)
        path += KExtWorkspace;
    // (Parte 2 · 3a, w3fix) never over a previous version (in its folder,
    // with its name): the work would live in a file its show's pruning may
    // take, never in the recent shows. Nothing is written
    if (refuseVersionTarget(path))
        return false;

    // Parte 2 · 3a, in this order: the show serialized once (its files
    // relative to its folder)...
    const QString workspaceBefore = m_doc->workspacePath();
    m_doc->setWorkspacePath(QFileInfo(path).absolutePath());
    const QByteArray bytes = workspaceBytes();

    // ... the file it replaces read once (its version, its .bak, who saved
    // it; a show too large is copied aside for its version instead)...
    const QString key = DtcPaths::fileKey(path);
    const ShowVersions::Previous previous =
        ShowVersions::readPrevious(path, restore || m_settings->versionsEnabled(), m_versions->language());

    // ... a file saved by a newer DMX Total Control with parts this one
    // doesn't know is never written over unasked (once per file and
    // session; the autosave never asks: it writes a recovery copy)...
    const ShowVersions::Creator target = ShowVersions::readCreator(previous.head);
    const bool newerTarget = previous.exists && ShowVersions::newerKind(target) == QLatin1String("format");
    if (newerTarget && m_overwriteConfirmed.contains(key) == false)
    {
        ShowVersions::dropPrevious(previous);
        m_doc->setWorkspacePath(workspaceBefore);
        m_saveConfirmation.insert(QStringLiteral("url"), QUrl::fromLocalFile(path));
        m_saveConfirmation.insert(QStringLiteral("path"), path);
        m_saveConfirmation.insert(QStringLiteral("name"), QFileInfo(path).completeBaseName());
        m_saveConfirmation.insert(QStringLiteral("version"), target.version);
        m_saveConfirmation.insert(QStringLiteral("format"), target.format);
        m_saveConfirmation.insert(QStringLiteral("safetyFormat"), target.safetyFormat);
        m_saveConfirmation.insert(QStringLiteral("safety"), ShowVersions::newerSafety(target));
        m_saveConfirmation.insert(QStringLiteral("proposed"), QUrl::fromLocalFile(olderVersionName(path)));
        // (w3fix: a Creator without its version: said without it)
        if (target.version.isEmpty())
            setLastError(tr("“%1” was saved with a newer version of DMX Total Control and has parts this version doesn't know: saving over it drops them")
                         .arg(QFileInfo(path).completeBaseName()));
        else
            setLastError(tr("“%1” was saved with DMX Total Control %2 and has parts this version doesn't know: saving over it drops them")
                         .arg(QFileInfo(path).completeBaseName(), target.version));
        qCInfo(lcDtc).noquote() << "save over a newer show waits for a confirmation:" << QFileInfo(path).absoluteFilePath()
                                << "(saved by" << target.version + ", format" << target.format << "safety"
                                << QString::number(target.safetyFormat) + ")";
        emit saveConfirmationChanged();
        return false;
    }

    // ... the version before the first save of this session kept beside it
    // as .bak, once per show, from those bytes. A show this session made
    // has none...
    const QString backup = keepBackup(key, path, previous);

    // ... the show written (from then on the file is this session's: never
    // kept as its .bak)...
    const bool written = writeShowFile(path, bytes);
    if (written)
        m_backedUp.insert(key);
    // Parte 2 · 3b («Copia en una segunda carpeta»): its job, with these same
    // $bytes (never read back from the disk) and the files of the show under
    // its folder (the fixture definitions are inside the show), also when
    // the write above failed (the copy may then be the only one). Never the
    // autosave (it doesn't come here). Returns at once: the worker copies
    if (bytes.isEmpty() == false && m_backup->active())
        m_backup->enqueue(path, bytes, backupFilesOf(this, path).companions, written == false);
    if (written == false)
    {
        // (no version: the old file is still there)
        ShowVersions::dropPrevious(previous);
        qCWarning(lcDtc).noquote() << "show not saved:" << path << "(" + s_writeFailure + ")";
        return false;
    }
    qCInfo(lcDtc).noquote() << "saved" << path;

    // ... then the file it replaced, as a version, in the worker (also with
    // the versions off for «Volver a esta versión» and a newer show written
    // over after its question)
    keepVersion(path, previous, bytes, restore || newerTarget, backup);

    // (w3fix) newer safety settings of the show open are not in the file
    // written: where they still are (said by the bar). Saved over the file
    // that has them, after its question said so: the bar goes (the pilot
    // stays red, seen: newerShowSafety until another show)
    if (m_newerShowSafety)
    {
        // (the file they came from written over: they are in its version now)
        const bool over = newerTarget && m_newerShowFile.isEmpty() == false && DtcPaths::fileKey(path) == DtcPaths::fileKey(m_newerShowFile);
        if (over)
            m_newerShowSafetyKeptIn.clear();
        else if (m_newerShowSafetyDropped == false)
            m_newerShowSafetyKeptIn = m_newerShowName;
        m_newerShowSafetyDropped = true;
        if (over && ShowVersions::newerSafety(target))
            m_newerShowSafetyAcknowledged = true;
        qCInfo(lcDtc).noquote() << "newer show: saved without its newer safety settings, still in"
                                << (m_newerShowSafetyKeptIn.isEmpty() ? QStringLiteral("its previous version")
                                                                      : QFileInfo(m_newerShowFile).absoluteFilePath());
    }

    setFileName(path);
    // (the show has a file now: no version open any more)
    setVersionOrigin(ShowVersions::Origin());
    m_doc->resetModified();
    // (Parte 2 · 6, w6fix: the fixtures of the file its opening couldn't
    // create aren't in the file written: «si guardas, se pierden» is past,
    // as when it is opened again. The autosave and the copy for QLC+ don't
    // come here: they keep them)
    if (m_doc->loadNotes().isEmpty() == false)
    {
        int dropped = 0;
        for (const Doc::LoadNote &note : m_doc->loadNotes())
            dropped += note.kind == Doc::LoadNote::NotCreated ? 1 : 0;
        if (dropped > 0)
            qCInfo(lcDtc).noquote() << QStringLiteral("show saved without %1 fixture(s) of its file that weren't loaded")
                                       .arg(dropped);
        m_doc->clearLoadNotes();
        m_check->schedule();
    }
    m_settings->addRecentShow(path);
    // (it is this version's show now: the bars of a newer one go; newer
    // safety settings stay said until another show: they were dropped)
    if (m_newerShow.isEmpty() == false || m_newerShowVersion.isEmpty() == false || m_newerShowSafety)
    {
        m_newerShow.clear();
        m_newerShowVersion.clear();
        emit newerShowChanged();
    }

    // the show is safe on disk now: its recovery copy goes
    if (m_recoveryFile.isEmpty() == false)
    {
        removeRecovery(m_recoveryFile);
        m_recoveryFile.clear();
    }
    // (Parte 2 · 2, w2b: and its copies put aside after a crash)
    m_startup->showSaved(path);
    if (m_lastAutosave.isEmpty() == false)
    {
        m_lastAutosave.clear();
        emit lastAutosaveChanged();
    }
    // (Parte 2 · 5: the show is safe on disk: the health pilot)
    emit saved(path);
    return true;
}

void DtcCore::keepVersion(const QString &path, const ShowVersions::Previous &previous, const QByteArray &bytes,
                          bool forced, const QString &backup)
{
    const bool enabled = m_settings->versionsEnabled();
    if (previous.exists == false || (enabled == false && forced == false))
    {
        ShowVersions::dropPrevious(previous);
        return;
    }
    // (the same bytes: nothing to keep, keepPrevious says so too)
    if (previous.copy.isEmpty() && previous.bytes == bytes)
        return;
    ShowVersions::Job job;
    job.show = QFileInfo(path).absoluteFilePath();
    job.previous = previous;
    // (with the versions off, a version kept on purpose prunes nothing)
    job.prune = enabled;
    job.keep = m_settings->versionsKeep();
    job.days = m_settings->versionsDays();
    job.language = m_versions->language();
    // (w3fix: its failure said as an error, with the .bak of this Save)
    job.forced = forced;
    job.backup = backup;
    m_versions->keepPreviousAsync(job, bytes);
}

QString DtcCore::keepBackup(const QString &key, const QString &path, const ShowVersions::Previous &previous)
{
    // (the old backup goes only once the new one is there)
    if (m_backedUp.contains(key))
        return QString();
    if (previous.exists == false)
    {
        m_backedUp.insert(key);
        return QString();
    }
    const QString backup = path + ".bak";
    const QString fresh = backup + ".new";
    QFile::remove(fresh);
    bool ok = false;
    if (previous.bytes.isEmpty() && previous.size > 0)
    {
        ok = QFile::copy(path, fresh);
    }
    else
    {
        QFile file(fresh);
        ok = file.open(QIODevice::WriteOnly) && file.write(previous.bytes) == previous.bytes.size() && file.flush();
        // (with the time of the show it keeps, as a copy has)
        if (ok)
            file.setFileTime(previous.time, QFileDevice::FileModificationTime);
        file.close();
    }
    // (not written: tried again at the next save, while the file is still
    // the one from before this session; the caller marks it once it isn't)
    if (ok == false)
    {
        QFile::remove(fresh);
        return QString();
    }
    m_backedUp.insert(key);
    QFile::remove(backup);
    // (not put in place: the new one stays as it is, never lost)
    if (QFile::rename(fresh, backup) == false)
        return QString();
    return backup;
}

bool DtcCore::refuseVersionTarget(const QString &path)
{
    QString of;
    if (ShowVersions::isVersionFile(path, &of) == false)
        return false;
    setLastError(tr("“%1” is a previous version of “%2”: choose another name")
                 .arg(QFileInfo(path).completeBaseName(), QFileInfo(of).completeBaseName()));
    qCInfo(lcDtc).noquote() << "save into a previous version refused:" << QFileInfo(path).absoluteFilePath();
    return true;
}

/*********************************************************************
 * Parte 2 · 3a: the versions of the show, a show of a newer version
 *********************************************************************/

void DtcCore::setVersionOrigin(const ShowVersions::Origin &origin)
{
    if (origin.isValid() == false && m_version.isValid() == false)
        return;
    m_version = origin;
    emit versionChanged();
    // (its title)
    emit fileNameChanged();
    followVersions();
}

void DtcCore::followVersions()
{
    if (m_versions == nullptr)
        return;
    if (m_version.isValid())
        m_versions->setShow(m_version.show, m_version.file);
    else
        m_versions->setShow(m_fileName);
}

bool DtcCore::openVersion(const QUrl &url)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    ShowVersions::Origin origin;
    if (ShowVersions::isVersionFile(path, &origin.show, &origin.time) == false)
    {
        setLastError(tr("%1 is not a previous version of a show").arg(path));
        return false;
    }
    origin.file = QFileInfo(path).absoluteFilePath();
    origin.show = QDir::cleanPath(origin.show);
    origin.showExists = QFileInfo::exists(origin.show);
    return loadShow(path, QString(), origin);
}

bool DtcCore::restoreVersion()
{
    if (m_version.isValid() == false)
    {
        setLastError(tr("No previous version is open"));
        return false;
    }
    // a Save over its show (whose file becomes a version first, always),
    // with the edits made since; the guard of a newer show too
    const ShowVersions::Origin origin = m_version;
    if (saveShowTo(origin.show, true) == false)
        return false;
    qCInfo(lcDtc).noquote() << "version restored:" << QFileInfo(origin.file).absoluteFilePath() << "over"
                            << QFileInfo(origin.show).absoluteFilePath();
    return true;
}

bool DtcCore::openOriginal()
{
    if (m_version.isValid() == false)
    {
        setLastError(tr("No previous version is open"));
        return false;
    }
    if (QFileInfo::exists(m_version.show) == false)
    {
        setLastError(tr("%1 is no longer there").arg(QDir::toNativeSeparators(m_version.show)));
        return false;
    }
    return openShow(QUrl::fromLocalFile(m_version.show));
}

bool DtcCore::refreshVersionOrigin()
{
    if (m_version.isValid() == false)
        return false;
    // (w3fix: one look, on a click: the show may have gone since it opened)
    const bool exists = QFileInfo::exists(m_version.show);
    if (exists != m_version.showExists)
    {
        m_version.showExists = exists;
        emit versionChanged();
    }
    return exists;
}

QUrl DtcCore::saveAsUrl() const
{
    if (m_version.isValid() == false)
        return QUrl();
    return QUrl::fromLocalFile(QDir(QFileInfo(m_version.show).absolutePath()).filePath(showTitle() + KExtWorkspace));
}

QString DtcCore::versionLabel() const
{
    return m_version.isValid() ? ShowVersions::label(m_version.time, ShowVersions::now()) : QString();
}

void DtcCore::confirmOverwrite(const QUrl &url)
{
    QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    if (path.isEmpty())
        return;
    if (path.endsWith(KExtWorkspace, Qt::CaseInsensitive) == false)
        path += KExtWorkspace;
    m_overwriteConfirmed.insert(DtcPaths::fileKey(path));
    qCInfo(lcDtc).noquote() << "overwrite confirmed:" << QFileInfo(path).absoluteFilePath();
    clearSaveConfirmation();
}

void DtcCore::acknowledgeNewerShowSafety()
{
    if (m_newerShowSafety == false || m_newerShowSafetyAcknowledged)
        return;
    // (the bar goes; newerShowSafety stays until another show: item 5's pilot)
    m_newerShowSafetyAcknowledged = true;
    qCInfo(lcDtc) << "newer show: its safety settings acknowledged";
    emit newerShowChanged();
}

/* (w3fix) The name of the show file $file for a sentence: «EDC», «EDC
 * (versión 2026-11-20 18.40)» for a previous version */
static QString newerShowNameOf(const QString &file)
{
    QString show;
    QDateTime time;
    if (ShowVersions::isVersionFile(file, &show, &time))
        return ShowVersions::title(show, time);
    return QFileInfo(file).completeBaseName();
}

void DtcCore::evaluateNewerShow(const QString &file)
{
    const QString kind = ShowVersions::newerKind(m_loadedCreator);
    const bool safety = ShowVersions::newerSafety(m_loadedCreator);
    m_newerShow = kind;
    m_newerShowVersion = kind.isEmpty() && safety == false ? QString() : m_loadedCreator.version;
    m_newerShowSafety = safety;
    m_newerShowSafetyAcknowledged = false;
    // (w3fix: where they are, until a Save drops them from the show open)
    m_newerShowFile = kind.isEmpty() && safety == false ? QString() : QFileInfo(file).absoluteFilePath();
    m_newerShowName = m_newerShowFile.isEmpty() ? QString() : newerShowNameOf(file);
    m_newerShowSafetyDropped = false;
    m_newerShowSafetyKeptIn.clear();
    if (kind.isEmpty() == false || safety)
        qCInfo(lcDtc).noquote().nospace() << "newer show: " << QFileInfo(file).absoluteFilePath() << " saved by "
                                             << m_loadedCreator.name << " " << m_loadedCreator.version << " (format "
                                             << m_loadedCreator.format << ", safety " << m_loadedCreator.safetyFormat
                                             << "; this is " << APPVERSION << ", format " << KShowFormat << ", safety "
                                             << KShowSafetyFormat << ")";
    emit newerShowChanged();
}

void DtcCore::clearNewerShow()
{
    m_loadedCreator = ShowVersions::Creator();
    m_newerShowFile.clear();
    m_newerShowName.clear();
    if (m_newerShow.isEmpty() && m_newerShowVersion.isEmpty() && m_newerShowSafety == false &&
        m_newerShowSafetyAcknowledged == false && m_newerShowSafetyDropped == false)
        return;
    m_newerShow.clear();
    m_newerShowVersion.clear();
    m_newerShowSafety = false;
    m_newerShowSafetyAcknowledged = false;
    m_newerShowSafetyDropped = false;
    m_newerShowSafetyKeptIn.clear();
    emit newerShowChanged();
}

void DtcCore::carryNewerShow(const QXmlStreamAttributes &root)
{
    const QString kind = root.value(KXMLDTCNewerShow).toString();
    const bool safety = root.value(KXMLDTCNewerSafety) == QLatin1String("1");
    if (kind.isEmpty() && safety == false)
        return;
    // (the stronger of what the copy's own root says and what it carries)
    auto strength = [](const QString &which) {
        return which == QLatin1String("format") ? 2 : which == QLatin1String("version") ? 1 : 0;
    };
    const QString version = root.value(KXMLDTCNewerVersion).toString();
    if (strength(kind) > strength(m_newerShow))
    {
        m_newerShow = kind;
        m_newerShowVersion = version;
    }
    else if (m_newerShowVersion.isEmpty())
    {
        m_newerShowVersion = version;
    }
    m_newerShowSafety = m_newerShowSafety || safety;
    const QString file = root.value(KXMLDTCNewerFile).toString();
    if (file.isEmpty() == false)
    {
        m_newerShowFile = file;
        m_newerShowName = newerShowNameOf(file);
    }
    if (root.value(KXMLDTCNewerSafetyDropped) == QLatin1String("1"))
    {
        m_newerShowSafetyDropped = true;
        m_newerShowSafetyKeptIn = root.value(KXMLDTCNewerSafetyKeptIn).toString();
    }
    qCInfo(lcDtc).noquote().nospace() << "newer show: the recovery copy says " << (kind.isEmpty() ? QStringLiteral("-") : kind)
                                         << " " << version << (safety ? ", newer safety settings" : "")
                                         << (m_newerShowSafetyDropped ? " (dropped at a Save)" : "") << " of "
                                         << (file.isEmpty() ? QStringLiteral("its show") : QFileInfo(file).absoluteFilePath());
    emit newerShowChanged();
}

void DtcCore::clearSaveConfirmation()
{
    if (m_saveConfirmation.isEmpty())
        return;
    m_saveConfirmation.clear();
    emit saveConfirmationChanged();
}

void DtcCore::simulateNewerShow(const QString &version, int format, int safety)
{
    m_loadedCreator = ShowVersions::Creator();
    m_loadedCreator.found = true;
    m_loadedCreator.name = QStringLiteral(APPNAME);
    m_loadedCreator.version = version;
    m_loadedCreator.format = qMax(1, format);
    m_loadedCreator.safetyFormat = qMax(1, safety);
    evaluateNewerShow(m_fileName.isEmpty() ? m_version.file : m_fileName);
}

/*********************************************************************
 * A copy for QLC+
 *********************************************************************/

/** The cuelists of $doc by name */
static QList<Cuelist *> cuelistsByName(const Doc *doc)
{
    QList<Cuelist *> cuelists;
    for (Function *f : doc->functions())
    {
        if (Cuelist *cl = qobject_cast<Cuelist *>(f))
            cuelists.append(cl);
    }
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::stable_sort(cuelists.begin(), cuelists.end(), [&collator](const Cuelist *a, const Cuelist *b) {
        return collator.compare(a->name(), b->name()) < 0;
    });
    return cuelists;
}

/** Whether $a and $b are the same file (one may not be there yet) */
static bool sameFile(const QString &a, const QString &b)
{
    const QString realA = QFileInfo(a).canonicalFilePath();
    const QString realB = QFileInfo(b).canonicalFilePath();
    if (realA.isEmpty() == false && realB.isEmpty() == false)
        return DtcPaths::fileKey(realA) == DtcPaths::fileKey(realB);
    return DtcPaths::fileKey(a) == DtcPaths::fileKey(b);
}

QVariantList DtcCore::qlcExportInfo(const QString &format, bool controls) const
{
    const bool sequence = format != QLatin1String("chaser");
    QVariantList list;
    for (const Cuelist *cl : cuelistsByName(m_doc))
    {
        const QlcExchange::CueSteps steps = QlcExchange::toSteps(m_doc, cl, sequence);
        QStringList lost = steps.lost;
        // DMX Total Control: QLC+ has no gate: its steps fire the protected
        // special effects with nothing armed and for as long as they say
        bool fires = false;
        for (const QlcExchange::Step &step : steps.steps)
            for (const SceneValue &scv : step.values)
                fires = fires || (scv.value > 0 && m_patch->isProtected(scv.fxi));
        if (fires)
            lost.append(tr("It fires protected special effects: QLC+ doesn't arm them nor limit their time"));
        if (controls)
        {
            QlcExchange::VcCueList widget;
            QlcExchange::controlsOf(cl->id(), m_mapping, m_playbacks, &widget, &lost);
        }
        QVariantMap info;
        info.insert("id", cl->id());
        info.insert("name", cl->name());
        info.insert("cues", cl->cueCount());
        info.insert("lost", lost);
        list.append(info);
    }
    return list;
}

QStringList DtcCore::qlcCopyWarnings() const
{
    QStringList lines;
    // DMX Total Control: the copy keeps their values (in the scenes and the
    // steps), and QLC+ fires them from anything (its Simple Desk, Identify)
    int effects = 0;
    for (const Fixture *fxi : m_doc->fixtures())
        if (m_patch->isProtected(fxi->id()))
            effects++;
    if (effects > 0)
        lines.append(tr("%n protected special effect(s): QLC+ doesn't arm them nor limit their time", "", effects));
    // (in its section, which QLC+ doesn't read: there they play as their scenes say)
    if (m_safety->parkedCount() > 0)
        lines.append(tr("%n parked fixture(s): QLC+ doesn't park channels", "", m_safety->parkedCount()));
    return lines;
}

QUrl DtcCore::qlcCopyUrl() const
{
    // (an example: in the folder of the shows, as for Save as)
    const QString folder = dialogFolder("show").toLocalFile();
    return localFileUrl(QDir(folder).filePath(showTitle() + QStringLiteral(" (QLC+)") + KExtWorkspace));
}

QList<Cuelist *> DtcCore::qlcOrder(const QVariantList &ids) const
{
    QSet<quint32> chosen;
    for (const QVariant &id : ids)
        chosen.insert(id.toUInt());

    QList<Cuelist *> order;
    auto take = [&](Function *f) {
        Cuelist *cl = qobject_cast<Cuelist *>(f);
        if (cl != nullptr && chosen.contains(cl->id()) && order.contains(cl) == false)
            order.append(cl);
    };
    for (int page = 0; page < m_playbacks->pageCount(); page++)
    {
        for (int slot = 0; slot < PlaybackManager::maxSlots(); slot++)
        {
            const int id = m_playbacks->functionAt(page, slot);
            if (id >= 0)
                take(m_doc->function(quint32(id)));
        }
    }
    for (Cuelist *cl : cuelistsByName(m_doc))
        take(cl);
    return order;
}

bool DtcCore::saveCopyForQlc(const QUrl &url, const QVariantList &ids, const QVariantMap &options)
{
    QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    if (path.isEmpty())
    {
        setLastError(tr("No file name given"));
        return false;
    }
    if (path.endsWith(KExtWorkspace, Qt::CaseInsensitive) == false)
        path += KExtWorkspace;

    const QList<Cuelist *> cuelists = qlcOrder(ids);
    if (cuelists.isEmpty())
    {
        setLastError(tr("Choose at least one cuelist"));
        return false;
    }
    // (w3fix: the show a version open comes from is this show too)
    if ((m_fileName.isEmpty() == false && sameFile(path, m_fileName)) ||
        (m_version.isValid() && sameFile(path, m_version.show)))
    {
        setLastError(tr("Choose another name: that file is this show"));
        return false;
    }
    // (Parte 2 · 3a, w3fix: never over a previous version)
    if (refuseVersionTarget(path))
        return false;
    const bool sequence = options.value("format").toString() != QLatin1String("chaser");
    const bool virtualConsole = options.value("virtualConsole", true).toBool();
    // (the keys and controller buttons go on the buttons of the Cue Lists)
    const bool controls = virtualConsole && options.value("controls", false).toBool();

    // the steps that take the place of the cuelists, with their IDs: made
    // here for the copy, never added to the show. Their scenes take IDs no
    // function of the show has
    std::vector<std::unique_ptr<Function>> made;
    quint32 nextId = 0;
    for (const Function *f : m_doc->functions())
        nextId = qMax(nextId, f->id() + 1);
    auto newId = [&]() {
        while (m_doc->function(nextId) != nullptr)
            nextId++;
        return nextId++;
    };

    QlcCopy copy;
    for (const Cuelist *cl : cuelists)
    {
        const QlcExchange::CueSteps steps = QlcExchange::toSteps(m_doc, cl, sequence);
        std::unique_ptr<Chaser> chaser(sequence ? new Sequence(m_doc) : new Chaser(m_doc));
        chaser->setID(cl->id());
        chaser->setName(cl->name());
        chaser->setPath(cl->path(true));
        chaser->setVisible(cl->isVisible());
        chaser->setPriority(cl->priority());
        chaser->setRunOrder(steps.runOrder);
        // (a Chase that plays its cues the other way)
        chaser->setDirection(steps.direction);
        chaser->setFadeInSpeed(cl->fadeInSpeed());
        chaser->setFadeOutSpeed(cl->fadeOutSpeed());
        chaser->setFadeInMode(Chaser::PerStep);
        chaser->setFadeOutMode(Chaser::PerStep);
        chaser->setDurationMode(Chaser::PerStep);

        auto addStep = [&](quint32 fid, const QlcExchange::Step &step, const QString &note) {
            ChaserStep chaserStep(fid, step.fadeIn, step.hold, step.fadeOut);
            chaserStep.duration = step.hold == Function::infiniteSpeed() ? step.hold : step.fadeIn + step.hold;
            chaserStep.note = note;
            if (sequence)
                chaserStep.values = step.values;
            chaser->addStep(chaserStep);
        };

        if (sequence)
        {
            // one hidden scene with every channel of the steps (at zero, as
            // QLC+ keeps it), and each step with all of its values
            auto bound = std::make_unique<Scene>(m_doc);
            bound->setID(newId());
            bound->setName(cl->name());
            bound->setPath(cl->path(true));
            bound->setVisible(false);
            for (const SceneValue &scv : steps.channels)
            {
                bound->addFixture(scv.fxi);
                bound->setValue(scv);
            }
            qobject_cast<Sequence *>(chaser.get())->setBoundSceneID(bound->id());
            for (const QlcExchange::Step &step : steps.steps)
                addStep(bound->id(), step, step.note);
            made.push_back(std::move(bound));
        }
        else
        {
            // a scene for each cue, in a folder of the cuelist
            const QString folder = cl->path(true).isEmpty() ? cl->name() : cl->path(true) + "/" + cl->name();
            for (const QlcExchange::Step &step : steps.steps)
            {
                auto scene = std::make_unique<Scene>(m_doc);
                scene->setID(newId());
                scene->setName(step.label);
                scene->setPath(folder);
                for (const SceneValue &scv : step.values)
                {
                    scene->addFixture(scv.fxi);
                    scene->setValue(scv);
                }
                addStep(scene->id(), step, step.note);
                made.push_back(std::move(scene));
            }
        }
        made.push_back(std::move(chaser));

        copy.replaced.insert(cl->id());
        if (virtualConsole)
        {
            QlcExchange::VcCueList widget;
            widget.caption = cl->name();
            widget.functionId = cl->id();
            widget.nextPrev = steps.nextPrevBehavior;
            widget.solo = steps.solo;
            if (controls)
                QlcExchange::controlsOf(cl->id(), m_mapping, m_playbacks, &widget, nullptr);
            copy.widgets.append(widget);
        }
    }
    // (the scenes before what plays them: QLC+ reads the steps against them)
    copy.writeFunctions = [&made](QXmlStreamWriter *writer) {
        for (const std::unique_ptr<Function> &f : made)
            f->saveXML(writer);
    };

    // the files of the show (audio, images) relative to the copy
    const QString workspace = m_doc->workspacePath();
    m_doc->setWorkspacePath(QFileInfo(path).absolutePath());
    const QByteArray bytes = workspaceBytes(&copy);
    m_doc->setWorkspacePath(workspace);
    // (Parte 2 · 3a: a copy written over a file keeps that file as a version,
    // as a Save does: the only way left to write over a show unprotected.
    // w3fix: and its .bak, once per file and session, also with the versions
    // off; a show of a newer format keeps its version on purpose)
    const ShowVersions::Previous previous =
        ShowVersions::readPrevious(path, m_settings->versionsEnabled(), m_versions->language());
    const bool newerTarget = previous.exists &&
                             ShowVersions::newerKind(ShowVersions::readCreator(previous.head)) == QLatin1String("format");
    const QString backup = keepBackup(DtcPaths::fileKey(path), path, previous);
    const bool ok = writeShowFile(path, bytes);
    if (ok)
    {
        m_backedUp.insert(DtcPaths::fileKey(path));
        keepVersion(path, previous, bytes, newerTarget, backup);
    }
    else
        ShowVersions::dropPrevious(previous);

    // QLC+ reads the definitions of the types it doesn't ship from a .qxf
    // beside the show (Parte 2 · 1): never over another file of that name
    m_qlcCopyNote.clear();
    if (ok)
    {
        const ShowFixtures::QlcFiles files = m_showFixtures->writeQlcFiles(QFileInfo(path).absolutePath());
        QStringList notes;
        if (files.written.isEmpty() == false)
            notes.append(tr("%n fixture definition(s) beside the copy", "", int(files.written.count())));
        QStringList left;
        for (const QString &name : files.kept)
            left.append(tr("%1 (another file has its name)").arg(name));
        for (const QString &name : files.impossible)
            left.append(tr("%1 (its name can't be a file name)").arg(name));
        if (left.isEmpty() == false)
            notes.append(tr("%n not copied: %1", "", int(left.count())).arg(left.join(QStringLiteral(", "))));
        m_qlcCopyNote = notes.join(QStringLiteral("; "));
        if (files.written.isEmpty() == false || left.isEmpty() == false)
            qCInfo(lcDtc) << "copy for QLC+:" << files.written.count() << "fixture definitions beside it," << left.count()
                          << "not written";
    }
    return ok;
}

QString DtcCore::qlcCopyNote() const
{
    return m_qlcCopyNote;
}

QList<QByteArray> DtcCore::qlcSections(const QlcCopy &copy) const
{
    QList<QByteArray> sections = m_foreignSections;
    if (copy.widgets.isEmpty())
        return sections;

    // the Cue Lists join the Virtual Console of the show (a QLC+ show), or
    // have one of their own
    for (QByteArray &section : sections)
    {
        QXmlStreamReader reader(section);
        if (reader.readNextStartElement() && reader.name() == QLatin1String("VirtualConsole"))
        {
            section = QlcExchange::mergeVirtualConsole(section, copy.widgets, nullptr);
            return sections;
        }
    }
    sections.prepend(QlcExchange::newVirtualConsole(copy.widgets, 0));
    return sections;
}

/*********************************************************************
 * QLC+ cue lists
 *********************************************************************/

int DtcCore::qlcCueListCount() const
{
    return m_qlcCueListCount;
}

/** The cuelist of $doc named $name (in any case), or nullptr */
static const Cuelist *cuelistNamed(const Doc *doc, const QString &name)
{
    for (const Function *f : doc->functions())
    {
        const Cuelist *cl = qobject_cast<const Cuelist *>(f);
        if (cl != nullptr && cl->name().compare(name, Qt::CaseInsensitive) == 0)
            return cl;
    }
    return nullptr;
}

/** The show $url read aside, with its Virtual Console in $console; nullptr
 *  (and $error) when it can't be read */
static Doc *loadQlcShow(Doc *doc, const QUrl &url, QByteArray *console, QString *error)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    return EffectExchange::loadShow(doc, path, nullptr, error, console);
}

QVariantList DtcCore::qlcCueLists(const QUrl &url)
{
    setLastError(QString());
    // this show, or another one read aside
    QByteArray console = virtualConsole();
    std::unique_ptr<Doc> other;
    if (url.isEmpty() == false)
    {
        QString error;
        other.reset(loadQlcShow(m_doc, url, &console, &error));
        if (other == nullptr)
        {
            setLastError(error);
            return QVariantList();
        }
    }
    Doc *source = other != nullptr ? other.get() : m_doc;

    QList<QlcExchange::Candidate> found = QlcExchange::candidates(source, console);
    // the steps alone are checked only when there are no cue lists
    const bool consoleLists = std::any_of(found.cbegin(), found.cend(), [](const QlcExchange::Candidate &c) {
        return c.kind == QLatin1String("vcCueList");
    });
    QVariantList list;
    for (QlcExchange::Candidate &candidate : found)
    {
        QlcExchange::checkSteps(source, &candidate, m_doc->masterTimer()->beatTimeDuration());
        const Cuelist *same = cuelistNamed(m_doc, candidate.name);
        QVariantMap info;
        info.insert("key", candidate.key);
        info.insert("kind", candidate.kind);
        info.insert("name", candidate.name);
        info.insert("functionId", candidate.functionId);
        info.insert("steps", candidate.steps);
        info.insert("warnings", candidate.warnings);
        info.insert("exists", same != nullptr ? same->name() : QString());
        info.insert("enabled", candidate.enabled);
        info.insert("checked", candidate.enabled && same == nullptr &&
                               (candidate.kind == QLatin1String("vcCueList") || consoleLists == false));
        list.append(info);
    }
    return list;
}

/** The buttons of the Cue Lists of $candidate (all of them, when several
 *  play its steps) as mappings of the cuelist $id: Next its GO, Previous its
 *  Back, Playback its Pause/Back, Stop its release. What isn't mapped goes
 *  to $lost. @return how many mappings were made */
static int mapCueListControls(ControlMapper *mapper, const QlcExchange::Candidate &candidate, quint32 id,
                              QStringList *lost)
{
    const QStringList targets = QlcExchange::cueListTargets();
    int count = 0;
    for (const QlcExchange::VcCueListInfo &info : candidate.lists)
    {
        const QList<QlcExchange::VcControl> buttons = { info.next, info.previous, info.playback, info.stop };
        for (int b = 0; b < buttons.count(); b++)
        {
            // (one at a time: a later button sees the mappings of the one before)
            for (const QVariantMap &m : QlcExchange::mappingsFrom(buttons.at(b), targets.at(b), id, mapper, lost))
            {
                mapper->addMapping(m);
                count++;
            }
        }
    }
    return count;
}

QString DtcCore::importQlcCueLists(const QUrl &url, const QVariantList &keys, const QVariantMap &options)
{
    QByteArray console = virtualConsole();
    std::unique_ptr<Doc> other;
    if (url.isEmpty() == false)
    {
        QString error;
        other.reset(loadQlcShow(m_doc, url, &console, &error));
        if (other == nullptr)
        {
            setLastError(error);
            return QString();
        }
    }
    Doc *source = other != nullptr ? other.get() : m_doc;
    // (the steps of another show stay in it)
    const bool replace = other == nullptr && options.value("replace", false).toBool();
    const int beatMs = m_doc->masterTimer()->beatTimeDuration();

    QHash<QString, QlcExchange::Candidate> byKey;
    for (const QlcExchange::Candidate &candidate : QlcExchange::candidates(source, console))
        byKey.insert(candidate.key, candidate);

    // the cuelists in the order of $keys, made beside their steps (in the
    // other show first) or in their place; and what each one comes from
    QList<quint32> made;
    QList<QlcExchange::Candidate> madeFrom;
    QStringList errors;
    int notConverted = 0;
    for (const QVariant &key : keys)
    {
        const auto it = byKey.constFind(key.toString());
        if (it == byKey.cend())
            continue;
        QlcExchange::StepsImport steps;
        QString error;
        Cuelist *cl = QlcExchange::toCuelist(source, it.value(), beatMs, &steps, &error);
        if (cl == nullptr)
        {
            errors << QStringLiteral("%1: %2").arg(it.value().name, error);
            continue;
        }
        if (replace)
        {
            // (it deletes the cuelist when it can't)
            if (m_cuelists->replaceSteps(qobject_cast<Chaser *>(source->function(it.value().functionId)), cl) == false)
                continue;
        }
        else if (source->addFunction(cl) == false)
        {
            delete cl;
            continue;
        }
        made.append(cl->id());
        madeFrom.append(it.value());
        notConverted += steps.notConverted;
    }

    // from another show: only the cuelists, on the fixtures of this one
    int missing = 0;
    if (other != nullptr && made.isEmpty() == false)
    {
        const QHash<quint32, quint32> copies = EffectExchange::importFunctions(m_doc, other.get(), made, &missing);
        QList<quint32> ids;
        QList<QlcExchange::Candidate> from;
        for (int i = 0; i < made.count(); i++)
        {
            if (copies.contains(made.at(i)) == false)
                continue;
            ids.append(copies.value(made.at(i)));
            from.append(madeFrom.at(i));
        }
        made = ids;
        madeFrom = from;
    }
    if (made.isEmpty())
    {
        setLastError(errors.isEmpty() ? tr("Choose at least one cue list") : errors.join(QLatin1Char('\n')));
        return QString();
    }

    // on the free playbacks of this page (one that took the place of steps
    // on this page is there already)
    int placed = 0;
    int full = 0;
    if (options.value("playbacks", true).toBool())
    {
        const int page = m_playbacks->currentPage();
        auto onPage = [&](quint32 id) {
            for (int slot = 0; slot < PlaybackManager::maxSlots(); slot++)
                if (m_playbacks->functionAt(page, slot) == int(id))
                    return true;
            return false;
        };
        for (quint32 id : std::as_const(made))
        {
            if (onPage(id) == false)
            {
                const int slot = m_playbacks->firstFreeSlot(page);
                if (slot < 0)
                {
                    full++;
                    continue;
                }
                m_playbacks->assign(page, slot, int(id));
            }
            placed++;
        }
    }

    // the keys and controller buttons of their Cue Lists, as mappings
    int mappings = 0;
    QStringList notMapped;
    if (options.value("controls", false).toBool())
    {
        for (int i = 0; i < made.count(); i++)
            mappings += mapCueListControls(m_mapping, madeFrom.at(i), made.at(i), &notMapped);
    }

    QStringList done;
    done << tr("%n cuelist(s) made", "", int(made.count()));
    if (placed > 0)
        done << tr("%n on playbacks", "", placed);
    if (full > 0)
        done << tr("%n with no free playback", "", full);
    if (mappings > 0)
        done << tr("%n mapping(s) made", "", mappings);
    if (notConverted > 0)
        done << tr("%n step(s) not converted", "", notConverted);
    if (missing > 0)
        done << tr("%n fixture(s) not found in this show", "", missing);
    done << notMapped << errors;

    m_doc->setModified();
    emit functionsChanged();
    emit modifiedChanged();
    return done.join(QStringLiteral(" · "));
}

void DtcCore::openStartupShow()
{
    // (also with a recovery copy offered: Recover puts the copy in its place
    // and Discard leaves it open, and the SHOW of a computer that starts on
    // its own isn't empty meanwhile. The autosave doesn't write over the copy)
    if (m_fileName.isEmpty() == false || m_settings->openLastShow() == false)
        return;

    QStringList recent = m_settings->recentShows();
    // Parte 2 · 2 (w2b): after an unclean end the start says which: the show
    // of what played; none when the last one closed the program while it
    // opened, nor in a safe start
    const QString show = m_startup->startupShow(recent.isEmpty() ? QString() : recent.first());
    if (show.isEmpty() == false)
        openShow(QUrl::fromLocalFile(show));
}

/*********************************************************************
 * Autosave & recovery
 *********************************************************************/

QString DtcCore::recoveryFilePath() const
{
    return recoveryFileFor(m_fileName);
}

QString DtcCore::recoveryFileFor(const QString &show)
{
    QDir dir(recoveryFolder());
    if (show.isEmpty())
    {
        dir.mkpath(".");
        return dir.filePath("autosave" + KExtWorkspace);
    }
    // its name (cut short) and its path: the shows of the same name in other
    // folders have copies of their own
    const QString hash = QString::fromLatin1(QCryptographicHash::hash(DtcPaths::fileKey(show).toUtf8(),
                                                                      QCryptographicHash::Sha1).toHex().left(8));
    dir.mkpath("autosave");
    return dir.filePath(QString("autosave/%1-%2%3").arg(QFileInfo(show).completeBaseName().left(60), hash, KExtWorkspace));
}

void DtcCore::findRecovery()
{
    // (the newest one, if a session left more than one)
    const QFileInfo untitled(recoveryFileFor(QString()));
    QFileInfoList copies;
    if (untitled.exists())
        copies.append(untitled);
    copies += QDir(recoveryFolder() + "/autosave").entryInfoList({ "*" + KExtWorkspace }, QDir::Files);
    for (const QFileInfo &copy : std::as_const(copies))
    {
        // the show it is a copy of: named by the file beside it
        QString show;
        if (copy.absoluteFilePath() != untitled.absoluteFilePath())
        {
            QFile names(copy.absoluteFilePath() + ".path");
            if (names.open(QIODevice::ReadOnly) == false)
                continue;
            show = QString::fromUtf8(names.readAll());
            if (show.isEmpty())
                continue;
        }
        if (m_hasRecovery && copy.lastModified() <= m_pendingTime)
            continue;
        m_hasRecovery = true;
        m_pendingRecovery = copy.absoluteFilePath();
        m_pendingShow = show;
        m_pendingTime = copy.lastModified();
        // (Parte 2 · 3a: an untitled copy of a version open says which, in the
        // file beside it, when that is not older than the copy)
        m_pendingVersion = show.isEmpty() ? ShowVersions::readRecoverySidecar(m_pendingRecovery) : ShowVersions::Origin();
    }
}

void DtcCore::removeRecovery(const QString &file)
{
    QFile::remove(file);
    QFile::remove(file + ".path");
    // (Parte 2 · 3a: the file that says it is a version goes with it)
    QFile::remove(ShowVersions::recoverySidecar(file));
}

void DtcCore::removeRecoveries(const QStringList &keep, bool aside)
{
    QSet<QString> kept;
    for (const QString &file : keep)
        if (file.isEmpty() == false)
            kept.insert(DtcPaths::fileKey(file));

    QStringList copies({ recoveryFileFor(QString()) });
    const QDir dir(recoveryFolder() + "/autosave");
    for (const QString &name : dir.entryList({ "*" + KExtWorkspace, "*" + KExtWorkspace + ".path" }, QDir::Files))
    {
        // (a name without its copy goes too)
        QString copy = dir.filePath(name);
        if (copy.endsWith(".path"))
            copy.chop(5);
        if (copies.contains(copy) == false)
            copies.append(copy);
    }
    for (const QString &copy : std::as_const(copies))
    {
        if (kept.contains(DtcPaths::fileKey(copy)))
            continue;
        // (Parte 2 · 2, w2b: aside, never deleted; a name without its copy
        // is of no use)
        if (aside && QFile::exists(copy))
            SessionGuard::putCopyAside(copy);
        else
            removeRecovery(copy);
    }
}

bool DtcCore::hasRecovery() const
{
    return m_hasRecovery;
}

QString DtcCore::recoveryShow() const
{
    if (m_hasRecovery == false)
        return QString();
    // (Parte 2 · 3a: «EDC (versión 2026-11-20 18.40)»)
    if (m_pendingShow.isEmpty() && m_pendingVersion.isValid())
        return ShowVersions::title(m_pendingVersion.show, m_pendingVersion.time);
    return m_pendingShow.isEmpty() ? tr("Untitled show") : QFileInfo(m_pendingShow).completeBaseName();
}

QString DtcCore::recoveryTime() const
{
    if (m_hasRecovery == false)
        return QString();
    return QLocale().toString(m_pendingTime, QLocale::ShortFormat);
}

bool DtcCore::recoverShow()
{
    if (m_hasRecovery == false)
        return false;

    const QString file = m_pendingRecovery;
    const QString show = m_pendingShow;
    m_hasRecovery = false;
    m_pendingRecovery.clear();
    m_pendingShow.clear();
    m_pendingTime = QDateTime();
    m_pendingVersion = ShowVersions::Origin();
    emit hasRecoveryChanged();
    // (older copies: aside, Parte 2 · 2, w2b)
    removeRecoveries({ file, m_recoveryFile }, true);

    // the copy as the show it was: a show with a file keeps it (Save writes
    // it there) and its files are found from its folder; an untitled show
    // stays untitled (Parte 2 · 3a: a version open stays that version, its
    // files found from its show's folder). Either way it has changes to save
    if (loadShow(file, show) == false)
    {
        // what could be read of a damaged copy is open, untitled and
        // modified: the next autosave protects it (w2b: the copy goes aside,
        // never deleted)
        SessionGuard::putCopyAside(file);
        return false;
    }
    // (the copy stays until the show is saved or left)
    m_recoveryFile = file;
    m_doc->setModified();
    qCInfo(lcDtc) << "recovery copy recovered";
    return true;
}

void DtcCore::discardRecovery()
{
    qCInfo(lcDtc) << "recovery copy discarded";
    // (the one offered, asked; Parte 2 · 2, w2b: older ones aside)
    if (m_hasRecovery && m_pendingRecovery.isEmpty() == false && DtcPaths::fileKey(m_pendingRecovery) != DtcPaths::fileKey(m_recoveryFile))
        removeRecovery(m_pendingRecovery);
    removeRecoveries({ m_recoveryFile }, true);
    m_hasRecovery = false;
    m_pendingRecovery.clear();
    m_pendingShow.clear();
    m_pendingTime = QDateTime();
    m_pendingVersion = ShowVersions::Origin();
    emit hasRecoveryChanged();
}

QString DtcCore::keepRecoveryAside()
{
    if (m_hasRecovery == false)
        return QString();
    const QString file = m_pendingRecovery;
    m_hasRecovery = false;
    m_pendingRecovery.clear();
    m_pendingShow.clear();
    m_pendingTime = QDateTime();
    m_pendingVersion = ShowVersions::Origin();
    // (the copy of the show open now stays where it is: the autosave's)
    const QString aside = DtcPaths::fileKey(file) == DtcPaths::fileKey(m_recoveryFile) ? QString() : SessionGuard::putCopyAside(file);
    // (whole paths in the log: the report takes them out whole, w2fix)
    qCInfo(lcDtc).noquote() << "recovery copy put aside:" << (aside.isEmpty() ? QStringLiteral("(not moved)")
                                                                              : QFileInfo(aside).absoluteFilePath());
    emit hasRecoveryChanged();
    return aside;
}

QString DtcCore::lastAutosave() const
{
    return m_lastAutosave;
}

/*********************************************************************
 * The files of the show
 *********************************************************************/

/** A file a show names as a path of this machine: empty for what is not a
 *  local file (a stream, a resource) */
static QString localFile(const QString &name)
{
    if (name.startsWith(QLatin1String("file:")))
        return QUrl(name).toLocalFile();
    if (name.contains(QLatin1String("://")) || name.startsWith(QLatin1String("qrc:")))
        return QString();
    return name;
}

/** The picture of a matrix that shows one, null for the others */
static RGBImage *matrixImage(RGBMatrix *matrix)
{
    RGBAlgorithm *algorithm = matrix->algorithm();
    if (algorithm == nullptr || algorithm->type() != RGBAlgorithm::Image)
        return nullptr;
    return static_cast<RGBImage *>(algorithm);
}

QStringList DtcCore::missingFiles() const
{
    return m_missingFiles;
}

QStringList DtcCore::showFilePaths() const
{
    // (Parte 2 · 6: what checkFiles() looks at, without looking)
    QStringList paths;
    auto add = [&paths](const QString &name) {
        const QString path = localFile(name);
        if (path.isEmpty() == false && paths.contains(path) == false)
            paths.append(path);
    };

    for (Function *f : m_doc->functions())
    {
        if (Audio *audio = qobject_cast<Audio *>(f))
            add(audio->getSourceFileName());
        else if (Video *video = qobject_cast<Video *>(f))
            add(video->sourceUrl());
        else if (RGBMatrix *matrix = qobject_cast<RGBMatrix *>(f))
        {
            QMutexLocker locker(&matrix->algorithmMutex());
            if (RGBImage *image = matrixImage(matrix))
                add(image->filename());
        }
    }
    for (const QString &image : pictures())
        add(image);
    return paths;
}

static ShowBackup::ShowFiles backupFilesOf(const DtcCore *core, const QString &show)
{
    // by where each file is: below the show's folder (any case, never «..»)
    // it is copied, whatever form the show keeps it in (the SHOW keeps its
    // pictures by their whole path); elsewhere it is counted. Strings only:
    // nothing here looks at the disk
    ShowBackup::ShowFiles files;
    files.show = show;
    if (show.isEmpty() || core->surface() == nullptr)
        return files;
    const QString folder = QDir::cleanPath(QFileInfo(show).absolutePath());
    QSet<QString> pictures;
    for (const QString &image : core->pictures())
    {
        const QString path = localFile(image);
        if (path.isEmpty() == false)
            pictures.insert(DtcPaths::fileKey(QDir(folder).absoluteFilePath(path)));
    }
    for (const QString &name : core->showFilePaths())
    {
        const QString path = QDir::cleanPath(QDir(folder).absoluteFilePath(name));
        if (ShowBackup::relativeUnder(path, folder).isEmpty())
            files.outside.append(path);
        else
            files.companions.append(path);
        if (pictures.contains(DtcPaths::fileKey(path)))
            files.pictures.append(path);
    }
    return files;
}

void DtcCore::setMissingFiles(const QStringList &missing)
{
    if (missing != m_missingFiles)
    {
        m_missingFiles = missing;
        emit missingFilesChanged();
    }
}

void DtcCore::checkFiles()
{
    QStringList missing;
    for (const QString &path : showFilePaths())
    {
        if (QFileInfo::exists(path) == false)
            missing.append(path);
    }
    setMissingFiles(missing);
}

int DtcCore::locateMissingFiles(const QUrl &folder)
{
    const QString root = folder.isLocalFile() ? folder.toLocalFile() : folder.toString();
    if (root.isEmpty() || m_missingFiles.isEmpty())
        return 0;

    // the names wanted, and where the first file of each name is in the
    // folder or below it (a whole disk is looked through only so far)
    QSet<QString> wanted;
    for (const QString &path : std::as_const(m_missingFiles))
        wanted.insert(QFileInfo(path).fileName().toLower());
    QHash<QString, QString> found;
    QDirIterator it(root, QDir::Files, QDirIterator::Subdirectories);
    for (int seen = 0; it.hasNext() && found.size() < wanted.size() && seen < 100000; seen++)
    {
        const QString path = it.next();
        const QString name = it.fileName().toLower();
        if (wanted.contains(name) && found.contains(name) == false)
            found.insert(name, path);
    }
    if (found.isEmpty())
        return 0;

    /* where a missing file is now, empty when it isn't missing or wasn't found */
    auto newPath = [&found](const QString &name) {
        const QString path = localFile(name);
        if (path.isEmpty() || QFileInfo::exists(path))
            return QString();
        return found.value(QFileInfo(path).fileName().toLower());
    };

    for (Function *f : m_doc->functions())
    {
        if (Audio *audio = qobject_cast<Audio *>(f))
        {
            const QString path = newPath(audio->getSourceFileName());
            if (path.isEmpty() == false)
                audio->setSourceFileName(path);
        }
        else if (Video *video = qobject_cast<Video *>(f))
        {
            const QString path = newPath(video->sourceUrl());
            if (path.isEmpty() == false)
                video->setSourceUrl(path);
        }
        else if (RGBMatrix *matrix = qobject_cast<RGBMatrix *>(f))
        {
            QMutexLocker locker(&matrix->algorithmMutex());
            RGBImage *image = matrixImage(matrix);
            const QString path = image != nullptr ? newPath(image->filename()) : QString();
            if (path.isEmpty() == false)
                image->setFilename(path);
        }
    }
    // (the SHOW keeps a picture as it was chosen: a file URL or a path)
    for (const QString &image : pictures())
    {
        const QString path = newPath(image);
        if (path.isEmpty())
            continue;
        const QString now = image.startsWith(QLatin1String("file:")) ? QUrl::fromLocalFile(path).toString() : path;
        m_surface->replaceImage(image, now);
        if (m_stage->picture().value("file").toString() == image)
            m_stage->relocatePicture(now);
    }

    const int before = m_missingFiles.size();
    checkFiles();
    const int count = before - m_missingFiles.size();
    if (count > 0)
    {
        m_doc->setModified();
        emit functionsChanged();
        emit modifiedChanged();
    }
    return count;
}

void DtcCore::slotAutosaveSettingsChanged()
{
    if (m_settings->autosaveEnabled())
        m_autosaveTimer->start(m_settings->autosaveMinutes() * 60 * 1000);
    else
        m_autosaveTimer->stop();
}

void DtcCore::slotAutosave()
{
    if (m_doc->isModified() == false)
        return;

    // a recovery copy of the show as it is, offered back after a crash. The
    // show file is never written (only Save does it), and the show is still
    // modified: closing without saving leaves the file as it was
    const QString path = recoveryFilePath();
    // (not over the copy a crashed session left, while it is offered)
    if (m_hasRecovery && DtcPaths::fileKey(path) == DtcPaths::fileKey(m_pendingRecovery))
        return;

    bool ok;
    if (m_fileName.isEmpty())
    {
        // Parte 2 · 3a: a version open: the file beside the copy says which
        // (its show, its time), written first, as the .path of a show with a
        // file; recovered, it is that version again (its files from its
        // show's folder). A plain untitled show: one left from before goes
        ok = true;
        const QString sidecar = ShowVersions::recoverySidecar(path);
        if (m_version.isValid())
        {
            QString error;
            ok = ShowVersions::writeRecoverySidecar(path, m_version, &error);
            if (ok == false)
            {
                s_writeFailure = QStringLiteral("could not write the file that names its version: ") + error;
                setLastError(tr("Unable to write %1 (%2)").arg(sidecar, error));
            }
        }
        else if (QFile::exists(sidecar))
        {
            QFile::remove(sidecar);
        }
        // the files of an untitled show (images, audio) are saved relative
        // to the copy, where they are found again (in memory they are absolute)
        if (ok)
        {
            const QString workspace = m_doc->workspacePath();
            m_doc->setWorkspacePath(QFileInfo(path).absolutePath());
            // (w3fix: with what this session says of a newer show)
            const QByteArray bytes = workspaceBytes(nullptr, true);
            m_doc->setWorkspacePath(workspace);
            ok = writeShowFile(path, bytes);
        }
        // (its time: never older than the copy, or it isn't trusted)
        if (ok && m_version.isValid())
            ShowVersions::syncRecoverySidecar(path);
    }
    else
    {
        // the files of a show with a file stay relative to its folder: it is
        // recovered as that show. The file beside the copy says which one,
        // and it is written first: a copy is never there without it (a
        // crash in between would leave a copy nobody offers), while a name
        // without its copy is just cleaned up
        QSaveFile names(path + ".path");
        ok = names.open(QIODevice::WriteOnly) && names.write(m_fileName.toUtf8()) >= 0 && names.commit();
        if (ok == false)
        {
            s_writeFailure = writeFailureText(names, "could not write the file with the name of its show");
            setLastError(tr("Unable to write %1 (%2)").arg(names.fileName(), names.errorString()));
        }
        else
        {
            // (w3fix: with what this session says of a newer show)
            ok = writeShowFile(path, workspaceBytes(nullptr, true));
        }
    }

    if (ok)
    {
        // (the copy of what the show was before: untitled, a damaged file)
        if (m_recoveryFile.isEmpty() == false && DtcPaths::fileKey(m_recoveryFile) != DtcPaths::fileKey(path))
            removeRecovery(m_recoveryFile);
        m_recoveryFile = path;
        m_lastAutosave = QTime::currentTime().toString("HH:mm");
        // (its whole path: the report takes it out whole, w2fix)
        qCInfo(lcDtc).noquote() << "autosaved" << QFileInfo(path).absoluteFilePath();
        emit lastAutosaveChanged();
    }
    else
    {
        qCWarning(lcDtc).noquote() << "autosave failed:" << path << "(" + s_writeFailure + ")";
        // nothing protects the show any more: the user must know
        emit autosaveFailed(m_lastError);
    }
}

void DtcCore::slotFunctionsChanged()
{
    // (Core.functions is read whole by many lists: once for a whole show)
    if (m_doc->isClearingOrLoading())
        return;
    emit functionsChanged();
}

void DtcCore::slotModified()
{
    if (m_doc->isClearingOrLoading())
        return;
    emit modifiedChanged();
}

void DtcCore::slotFunctionRemoved(quint32 id)
{
    if (m_clearing)
        return;
    // the functions that jumped to it jump nowhere (a function made later
    // may get its ID)
    for (Function *f : m_doc->functions())
    {
        if (f->jumpTo() >= 0 && quint32(f->jumpTo()) == id)
            f->setJumpTo(Function::jumpNone());
    }
}

QUrl DtcCore::localFileUrl(const QString &path) const
{
    return QUrl::fromLocalFile(path);
}

/** The folder of a show of the user, empty for a recovery copy or a show
 *  installed with the program (the examples) */
static QString userShowFolder(const QString &show)
{
    if (show.isEmpty() || isRecoveryCopy(show))
        return QString();
    const QString folder = QFileInfo(show).absolutePath();
    const QString examples = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("Examples"));
    if (DtcPaths::fileKey(folder) == DtcPaths::fileKey(examples) || QFileInfo(folder).isDir() == false)
        return QString();
    return folder;
}

QUrl DtcCore::dialogFolder(const QString &kind) const
{
    // (pictures, sounds...: where they were taken from last, while it is there)
    if (kind != QLatin1String("show"))
    {
        const QString used = m_settings->dialogFolder(kind);
        if (used.isEmpty() == false && QFileInfo(used).isDir())
            return QUrl::fromLocalFile(used);
    }
    // (Parte 2 · 3a: a version open: the folder of its show)
    QString folder = userShowFolder(m_fileName.isEmpty() && m_version.isValid() ? m_version.show : m_fileName);
    const QStringList recent = m_settings->recentShows();
    for (int i = 0; folder.isEmpty() && i < recent.count(); i++)
        folder = userShowFolder(recent.at(i));
    if (folder.isEmpty())
        folder = showsFolder();
    return QUrl::fromLocalFile(folder);
}

void DtcCore::dialogUsed(const QString &kind, const QUrl &file)
{
    // (the dialogs of the shows start at the show)
    if (kind == QLatin1String("show") || file.isLocalFile() == false)
        return;
    const QFileInfo info(file.toLocalFile());
    m_settings->setDialogFolder(kind, info.isDir() ? info.absoluteFilePath() : info.absolutePath());
}

QString DtcCore::showsFolder() const
{
    const QString folder = m_showsFolder.isEmpty()
                         ? QDir(DtcPaths::documentsFolder()).filePath("DMXTotalControl")
                         : m_showsFolder;
    QDir().mkpath(folder);
    return folder;
}

void DtcCore::setShowsFolder(const QString &folder)
{
    m_showsFolder = folder;
}

void DtcCore::slotGrandMasterModeChanged()
{
    m_doc->inputOutputMap()->setGrandMasterChannelMode(m_settings->grandMasterIntensityOnly()
                                                       ? GrandMaster::Intensity
                                                       : GrandMaster::AllChannels);
}

void DtcCore::setControlValue(QObject *control, qreal value)
{
    if (control)
        control->setProperty("value", value);
}

void DtcCore::keepPress(QObject *control)
{
    if (QQuickItem *item = qobject_cast<QQuickItem *>(control))
    {
        item->setKeepMouseGrab(true);
        item->setKeepTouchGrab(true);
    }
}

void DtcCore::copyToClipboard(const QString &text)
{
    if (QGuiApplication::clipboard() != nullptr)
        QGuiApplication::clipboard()->setText(text);
}

/*********************************************************************
 * Help
 *********************************************************************/

QString DtcCore::manualPage(const QString &name) const
{
    // only the pages of the manual: a name, never a path
    static const QRegularExpression valid(QStringLiteral("^[a-z0-9-]+$"));
    if (valid.match(name).hasMatch() == false)
        return QString();
    // in the language of the app where the page is translated, else the
    // original (Spanish)
    const QString language = manualLanguage();
    const bool translated = language.isEmpty() == false &&
                            QFile::exists(QStringLiteral(":/manual/%1/%2.md").arg(language, name));
    QFile file(translated ? QStringLiteral(":/manual/%1/%2.md").arg(language, name)
                          : QStringLiteral(":/manual/%1.md").arg(name));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text) == false)
        return QString();
    QString markdown = QString::fromUtf8(file.readAll());
    // a translation is in a folder of its own and shows the pictures of the
    // original (the panel finds them from :/manual)
    if (translated)
        markdown.replace(QLatin1String("](../img/"), QLatin1String("](img/"));
    return markdown;
}

QString DtcCore::manualLanguage() const
{
    // the language the interface is in (no translation: English), where the
    // manual has it; Spanish is the original
    QString language = m_uiLanguage.isNull() ? QLocale().name() : m_uiLanguage;
    language = language.isEmpty() ? QStringLiteral("en") : language.section(QLatin1Char('_'), 0, 0);
    if (language != QLatin1String("es") && QFile::exists(QStringLiteral(":/manual/%1/index.md").arg(language)))
        return language;
    return QString();
}

void DtcCore::setUiLanguage(const QString &language)
{
    m_uiLanguage = language.isNull() ? QStringLiteral("") : language;
    // (Parte 2 · 3a: the name of a versions folder made: «Versiones»...)
    m_versions->setLanguage(m_uiLanguage);
}

QVariantList DtcCore::examples() const
{
    // installed next to the program (dtc/examples in the sources)
    QVariantList list;
    const QDir dir(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("Examples")));
    const QFileInfoList files = dir.entryInfoList({ QStringLiteral("*.qxw") }, QDir::Files, QDir::Name);
    for (const QFileInfo &file : files)
        list.append(QVariantMap({ { "name", file.completeBaseName() },
                                  { "url", QUrl::fromLocalFile(file.absoluteFilePath()) } }));
    return list;
}

/** A place of the manual a link or a button can open: a line of its own
 *  <a id="name"></a> (the same in every language) */
static const QRegularExpression &manualAnchorLine()
{
    static const QRegularExpression line(QStringLiteral("^[ \\t]*<a (?:id|name)=\"([^\"]+)\"[ \\t]*>[ \\t]*</a>[ \\t]*$"),
                                         QRegularExpression::MultilineOption);
    return line;
}

QString DtcCore::manualAnchor(const QString &heading)
{
    // as GitHub and the web site write them: small letters, the spaces as
    // hyphens, without punctuation (an apostrophe joins its words: «Options
    // d’un bouton» is "options-dun-bouton", «L'elenco» is "lelenco")
    QString anchor;
    for (const QChar c : heading.trimmed().toLower())
    {
        if (c.isLetterOrNumber() || c.isMark() || c == QLatin1Char('-') || c == QLatin1Char('_'))
            anchor += c;
        else if (c == QLatin1Char(' '))
            anchor += QLatin1Char('-');
    }
    return anchor;
}

/** $text by the rule of manualAnchor, as a link and a heading are compared
 *  when no anchor is the same: without accents, a run of hyphens as one
 *  («Suspensión selectiva de USB», "suspension-selectiva-de-usb" and
 *  "Suspensión-selectiva--de-USB" are the same) */
static QString manualSlug(const QString &text)
{
    const QString plain = DtcCore::manualAnchor(text).normalized(QString::NormalizationForm_D);
    QString slug;
    bool gap = false;
    for (const QChar c : plain)
    {
        if (c.category() == QChar::Mark_NonSpacing)
            continue;
        if (c.isLetterOrNumber())
        {
            if (gap && slug.isEmpty() == false)
                slug += QLatin1Char('-');
            slug += c;
            gap = false;
        }
        else
        {
            gap = true;
        }
    }
    return slug;
}

/** Markdown of the manual as HTML for the help panel */
static QString manualToHtml(QString markdown, int width)
{
    // (the places links open are not shown)
    markdown.remove(manualAnchorLine());
    QTextDocument doc;
    doc.setMarkdown(markdown, QTextDocument::MarkdownDialectGitHub);
    QString html = doc.toHtml();
    // the screenshots fit the panel (the Text of QML shows them at their size)
    static const QRegularExpression image(QStringLiteral("<img src=\"([^\"]+)\"[^>]*/?>"));
    html.replace(image, QStringLiteral("<img src=\"\\1\" width=\"%1\" />").arg(qMax(100, width)));
    // the font and the colour of the links come from the panel (its theme)
    static const QRegularExpression bodyStyle(QStringLiteral("<body style=\"[^\"]*\">"));
    html.replace(bodyStyle, QStringLiteral("<body>"));
    static const QRegularExpression linkColour(QStringLiteral(" ?color:#0000ff;"), QRegularExpression::CaseInsensitiveOption);
    html.remove(linkColour);
    return html;
}

QString DtcCore::manualHtml(const QString &name, int width) const
{
    const QString markdown = manualPage(name);
    if (markdown.isEmpty())
        return QString();
    return manualToHtml(markdown, width);
}

QString DtcCore::manualHtmlBefore(const QString &name, const QString &anchor, int width) const
{
    const QString markdown = manualPage(name);
    const qsizetype at = manualAnchorAt(markdown, anchor);
    if (at <= 0)
        return QString();
    return manualToHtml(markdown.left(at), width);
}

qsizetype DtcCore::manualAnchorAt(const QString &markdown, const QString &anchor)
{
    const QString wanted = manualSlug(anchor);
    if (markdown.isEmpty() || wanted.isEmpty())
        return -1;

    // a place of its own with that name, else the heading whose anchor it
    // is, else a heading with those words (accents aside: «Auswahlen» is
    // not «Auswählen», though it is the first with those words)
    QRegularExpressionMatchIterator places = manualAnchorLine().globalMatch(markdown);
    while (places.hasNext())
    {
        const QRegularExpressionMatch place = places.next();
        if (manualSlug(place.captured(1)) == wanted)
            return place.capturedStart();
    }
    static const QRegularExpression heading(QStringLiteral("^#{1,6}[ \\t]+(.+?)[ \\t#]*$"),
                                            QRegularExpression::MultilineOption);
    const QString exact = manualAnchor(anchor);
    qsizetype words = -1;
    QRegularExpressionMatchIterator headings = heading.globalMatch(markdown);
    while (headings.hasNext())
    {
        const QRegularExpressionMatch match = headings.next();
        if (manualAnchor(match.captured(1)) == exact)
            return match.capturedStart();
        if (words < 0 && manualSlug(match.captured(1)) == wanted)
            words = match.capturedStart();
    }
    return words;
}
