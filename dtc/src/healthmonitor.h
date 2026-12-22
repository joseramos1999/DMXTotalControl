/*
  DMX Total Control
  healthmonitor.h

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

#ifndef HEALTHMONITOR_H
#define HEALTHMONITOR_H

#include <QObject>
#include <QVariant>
#include <QElapsedTimer>
#include <QTimer>
#include <QHash>
#include <QSet>
#include <QPair>
#include <QStringList>

#include <functional>

#include "setupprobes.h"

class DtcCore;

/**
 * Parte 2 · 5 «Piloto de salud del directo» (Core.health): one place, on
 * every page, also with the SHOW locked and on the phone, that turns amber
 * or red and says in a few words what is wrong with the computer and its
 * connections now, keeps a short history, leads to where it is fixed and
 * can light a pad.
 *
 * It only looks: it never reconnects, reopens, rescans, stops or changes a
 * setting. Every second (and on some signals) it gathers its readings
 * (gather(): the patches, the engine's counters, the CPU, the battery, the
 * remote, what other parts own) and judges them (evaluate(), pure: a fake
 * clock in the tests). It never asks a plugin for its lines, never lists
 * the universes or the devices of the mappings (each Art-Net, sACN or OSC
 * listing reads every network card): the probes of SetupProbes read the
 * patches and the NetworkWatcher's snapshot.
 *
 * The sources, each with its enter and leave delay (a condition shorter
 * than its enter delay never shows; a dip shorter than its leave delay
 * never clears it; a level goes up at once, down after the leave delay):
 * outputs (a patch waiting for its line, a line there that doesn't open:
 * red with fixtures, amber without; 1 s / at once), network (an address of
 * Art-Net, sACN or OSC gone or without a connection; 4 s / at once),
 * controllers (enabled with mappings: gone, not opening, reopening; 2 s /
 * at once), timing (frames lost and gaps of the output), cpu (6 s / 10 s,
 * never red), engine (the output not advancing), autosave, battery, remote
 * (10 s), and what other parts own (a show with newer safety settings
 * after «Entendido», a version that couldn't be kept, the live snapshot not
 * written, the second copy of item 3b once it exists), and report() for
 * later parts. GUI stalls (the watchdog of item 2) go to the history only.
 *
 * What is missing since the show opened (the environment problems found
 * before the check of the opening settled, SetupCheck, at most OpenBoundMs
 * after the opening began) is amber, without a toast: the check of the
 * opening tells it; red is only what is lost during the session, and a red
 * loss stays red when a show is opened again while it is still missing.
 * «Ocultar por ahora» (SetupCheck::hidden()) quiets an amber problem of its
 * key, never a red loss.
 *
 * Toasts (problemRaised, problemResolved): an error, and its end, once per
 * history line; none for the sources that tell themselves (controllers,
 * autosave, battery, the newer show, versions, the second copy), never for
 * warnings. «Resuelto» waits for the 10 s in which a problem that comes back
 * is the same history line (a flap): told once, when it really ended. A
 * stall of the output is one problem: the engine's («La salida no avanza»)
 * takes over the late frames it caused in its first second, on the same
 * toast.
 */
class HealthMonitor : public QObject
{
    Q_OBJECT

    /** "ok", "warning", "error": the worst of the problems */
    Q_PROPERTY(QString level READ level NOTIFY changed)
    /** The text of the newest problem of the worst level (empty: none) */
    Q_PROPERTY(QString summary READ summary NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    /** The problems not seen yet (markSeen()) */
    Q_PROPERTY(int unseen READ unseen NOTIFY changed)
    /** The problems now, errors first, the newest first: [{ key, source,
     *  level ("error", "warning"), text (short), detail (this screen only:
     *  it may name a path, a line, an address), publicText (English, nothing
     *  private), page ("outputs", "mappings", "options", "": the detail is
     *  the advice), target (for window.showProblem: { page, view, ids,
     *  universes, device, functionId, mappingId, manufacturer, model }),
     *  since ("HH:mm"), sinceMs (ms since 1970), seen, sinceOpen (missing
     *  since the show opened: amber) }] */
    Q_PROPERTY(QVariantList problems READ problems NOTIFY changed)
    /** The last 50 problems of the session, the newest first (kept across
     *  shows, never saved): [{ key, source, level (the highest it reached),
     *  text, publicText, startedAt, endedAt (ms since 1970, -1: still on),
     *  start ("HH:mm"), durationMs, running }] */
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    /** One more at each new problem and each level up (the pilot flashes) */
    Q_PROPERTY(int serial READ serial NOTIFY changed)
    /** What it watches, for «Vigilando…» when all is well: { universes (with
     *  an output that is open), controllers [names], networks [addresses],
     *  cpu (this program, %; -1 unknown), systemCpu (the computer), lost
     *  (frames lost in the last minute), autosave ("HH:mm" of the last
     *  copy, "" none), onBattery, batteryPercent } */
    Q_PROPERTY(QVariantMap watching READ watching NOTIFY watchingChanged)
    /** Universe (0-based, as a string) -> { level, text, key }: the outputs
     *  and networks of the problems now (Salidas; a controller's problem is
     *  never there: its input universe may send a working output) */
    Q_PROPERTY(QVariantMap universeProblems READ universeProblems NOTIFY changed)

public:
    enum Level
    {
        Ok = 0,
        Warning = 1,
        Error = 2
    };

    /** The engine counters of a universe */
    struct UniverseReading
    {
        int index = 0;
        /** Its thread runs */
        bool running = false;
        quint64 framesDone = 0;
        quint64 droppedFrames = 0;
    };

    /** What a source says now about one problem */
    struct Candidate
    {
        QString key;
        QString source;
        Level level = Warning;
        QString text;
        QString detail;
        QString publicText;
        /** For the phone: short, no live numbers, nothing private */
        QString remoteText;
        QString page;
        QVariantMap target;
        int enterMs = 0;
        int leaveMs = 0;
        /** The source tells it itself: no toast of the pilot */
        bool selfTold = false;
        /** Of the environment of this computer (outputs, network,
         *  controllers): the rule of the opening applies */
        bool environment = false;
        /** Seen from the start (newer safety settings, after «Entendido») */
        bool seen = false;
        /** When it began (ms since 1970, item 4's since), -1: now */
        qint64 sinceMs = -1;
        /** The universes whose output it concerns (0-based, Salidas: the
         *  outputs and the networks only) */
        QList<int> universes;
        /** The key of its toast (empty: its key). The output that stands
         *  still and the late frames share one: the engine's toast takes the
         *  place of the late frames' of the same stall */
        QString toastKey;
    };

    /** Everything a judgement reads (gather(); the tests make their own) */
    struct Readings
    {
        /** The environment could be read (no show loading): else the
         *  problems of the environment stay as they were */
        bool environmentRead = false;
        /** The probes' problems of the outputs, the network and the
         *  controllers (only the kinds of the pilot are taken) */
        QList<SetupProblem> environment;
        /** Controller key -> when its state began (item 4), ms since 1970 */
        QHash<QString, qint64> controllerSince;
        /** What it watches: the universes with an output open, the names
         *  of the controllers enabled with mappings, the network addresses
         *  of the patches, the time of the last autosave */
        int universesOut = 0;
        QStringList controllers;
        QStringList networks;
        QString lastAutosave;

        /* the engine */
        bool ticking = false;
        /** The timer's last start() didn't make it tick (MasterTimer::
         *  startFailed(): a stop never sets it) */
        bool timerStartFailed = false;
        quint64 ticksDone = 0;
        quint64 lateTicks = 0;
        quint64 skippedFrames = 0;
        qint64 longestGapMs = 0;
        qint64 msSinceLastTick = -1;
        quint64 timerStarts = 0;
        int frequency = 50;
        QList<UniverseReading> universes;
        /** A plugin changed its lines since the last reading (a hot plug) */
        bool reconfigured = false;

        /* the processor, % (-1 unknown) */
        int processCpu = -1;
        int systemCpu = -1;

        /* the power */
        bool onBattery = false;
        bool batteryLow = false;
        int batteryPercent = -1;
        bool showMode = false;

        /* the remote control */
        bool remoteEnabled = false;
        bool remoteRunning = false;
        bool remoteOnNetwork = true;
        int remoteClients = 0;
        QString remoteError;

        /* what other parts own */
        /** A show with newer safety settings, after «Entendido» (3a) */
        bool newerSafety = false;
        /** The universes whose DMX input doesn't come (DmxInputs::lost) */
        QList<int> inputsLost;
        /** LiveSnapshot::writeFailed (item 2) */
        bool liveSnapshotFailed = false;
        /** GuiWatchdog::stalls() and lastStallMs() (item 2) */
        int guiStalls = 0;
        qint64 guiLastStallMs = 0;
        /** Parte 2 · 3b seam: the second copy (setBackupSource): { state
         *  (3b's Core.backup.state: "off", "ok", "copying", "waiting",
         *  "failing"; anything but "ok", "off" and "copying" is a problem),
         *  text and detail (this screen only: they may name the folder),
         *  remoteText (the phone) and publicText (the bug report, the session
         *  log): these two leave the computer, never a path, an address, a
         *  user or computer name, a serial number; (w6fix) aside: the same
         *  four of the copies kept aside (another computer had changed
         *  them), a problem of its own whatever the state }; empty: none */
        QVariantMap backup;

        /* the opening of the show */
        /** The check of the opening hasn't settled yet (SetupCheck) */
        bool openSettling = false;
        /** «Ocultar por ahora» */
        QSet<QString> hidden;
    };

    /** A problem that clears and comes back within this is the same one */
    static constexpr int FlapMs = 10000;
    /** The history keeps this many */
    static constexpr int HistorySize = 50;
    /** What comes this long after the check of the opening settled is still
     *  of the opening (its network cards are read in a worker) */
    static constexpr int OpenLateMs = 3000;
    /** The opening is this long at most while its check waits (the dialogs
     *  of the start hold it, the guide of the first steps can stand for
     *  long): what is lost later is a loss of the session, red */
    static constexpr int OpenBoundMs = 10000;

    explicit HealthMonitor(DtcCore *core, QObject *parent = nullptr);
    ~HealthMonitor();

    QString level() const;
    QString summary() const;
    int count() const;
    int unseen() const;
    QVariantList problems() const;
    QVariantList history() const;
    int serial() const;
    QVariantMap watching() const;
    QVariantMap universeProblems() const;

    /** For the pad (target "health", ControlMapper): 0 all well, 1 an error
     *  not seen, 2 only warnings, 3 errors, all seen */
    int padState() const;

    /** The pad was pressed, the popup opened: the problems now are seen
     *  (errors and warnings); a new one or a level up is not */
    Q_INVOKABLE void markSeen();
    /** Later parts: a problem with no delays of its own (the reporter
     *  debounces): $level "error" or "warning"; the same $key replaces it.
     *  $text and $detail are shown on this computer only (they may name a
     *  folder, an address). What leaves the computer has nothing private (no
     *  path, address, user or computer name, serial number): $publicText
     *  goes to the bug report and the session log, $remoteText to the phone
     *  (empty: «A problem on the computer», never $text) */
    Q_INVOKABLE void report(const QString &key, const QString &level, const QString &text,
                            const QString &detail = QString(), const QString &page = QString(),
                            const QString &publicText = QString(), const QString &remoteText = QString());
    Q_INVOKABLE void clearReport(const QString &key);

    /** The newest $count lines of the history for «Contar el fallo», English,
     *  public texts only: "22:41 · error · Universe 1: output waiting (DMX
     *  USB) · 35 s" */
    QStringList historyForReport(int count) const;
    /** The block "health" of the phone's state: { level, serial, count (all
     *  of them, as count()), items [{ level, text (short, no live numbers,
     *  nothing private), since ("HH:mm") }] }: five items at most, errors
     *  first. Never a detail */
    QVariantMap remoteState() const;

    /** The 1 s timer (~DtcCore stops it first) */
    void start();
    void stop();
    bool running() const;
    /** Gathers and judges now */
    void tick();
    /** Everything read now (no plugin is asked) */
    Readings gather();
    /** The judgement at $nowMs (the monotonic clock of now()) */
    void evaluate(const Readings &readings, qint64 nowMs);
    /** The monotonic clock, ms */
    qint64 now() const;

    /** A show cleared (DtcCore::clearShow): its autosave and version
     *  failures go */
    void showCleared();

    /** Developer (--health, screenshots): these problems shown, as their
     *  sources say them: "output:error,cpu:warning" (output, network,
     *  controller, timing, cpu, engine, autosave, battery, remote) */
    void simulate(const QString &list);

    /** Tests: the states of the controllers instead of those of
     *  ControlMapper::deviceStates() (item 4 «Los controladores MIDI se
     *  reconectan solos», the source by default, also «Revisar»'s): [{ key,
     *  name, kind, mappings, universe, state ("ok", "gone", "reopening",
     *  "openFailed" or "failed": there but it doesn't open), reason, since
     *  (ms since 1970) }]. It must read the patches and what it knows only,
     *  never a plugin's lines: the pilot polls it every second. With the
     *  default source, also a controller not there when the show opened, of
     *  a plugin whose ports aren't found by name: the input the show asked
     *  for and didn't get (InputOutputMap::unmatchedPatches(): "absent") */
    void setDeviceStatesSource(const std::function<QVariantList()> &source);
    /** Parte 2 · 3b: the state of the second copy (see Readings::backup:
     *  its remoteText and publicText leave the computer, nothing private) */
    void setBackupSource(const std::function<QVariantMap()> &source);

    /** Tests: the monotonic clock (ms) and, from it, the wall clock */
    void setClockForTest(const std::function<qint64()> &now);
    /** Tests: this network snapshot instead of the NetworkWatcher's */
    void setNetworkSnapshotForTest(const NetworkWatcher::Snapshot &snapshot);
    /** Tests: (process, computer) CPU loads instead of the core's */
    void setCpuReaderForTest(const std::function<QPair<int, int>()> &reader);

signals:
    void changed();
    void historyChanged();
    void watchingChanged();
    /** An error to tell (a red toast): its text, the first sentence of its
     *  detail, the key of its toast (its key; the same one for the output
     *  that stands still and the late frames: one replaces the other) */
    void problemRaised(const QString &text, const QString &detail, const QString &key);
    /** That error ended («Resuelto: …»), told once the 10 s in which it
     *  could come back (the same history line) went by */
    void problemResolved(const QString &text, const QString &key);

private slots:
    void notePluginConfigurationChanged();

private:
    struct Track
    {
        Candidate c;
        /** When the condition began (monotonic ms) */
        qint64 conditionSince = -1;
        /** The condition went (monotonic ms), -1: it is on */
        qint64 goneSince = -1;
        /** The shown level is higher than the condition since then */
        qint64 lowerSince = -1;
        /** The level shown, Ok: not shown yet */
        Level shown = Ok;
        /** When it was shown first (monotonic ms) */
        qint64 shownAt = -1;
        /** When it began (ms since 1970) */
        qint64 sinceWall = -1;
        bool seen = false;
        bool sinceOpen = false;
        int historyId = -1;
        bool raisedTold = false;
        /** When its toast was told (monotonic ms) */
        qint64 raisedAt = -1;
        bool resolvedTold = false;
        /** Quiet: hidden for now (amber) */
        bool quiet = false;
    };
    struct Ended
    {
        Track track;
        qint64 endedAt = -1;
        /** «Resuelto» to tell once it doesn't come back within FlapMs */
        bool tellEnd = false;
        /** It ended while a show was opening */
        bool inOpenWindow = false;
    };
    struct HistoryEntry
    {
        int id = 0;
        QString key;
        QString source;
        Level level = Warning;
        QString text;
        QString publicText;
        qint64 startedAt = -1;
        qint64 endedAt = -1;
    };
    /** One second of the output: what it lost, its longest gap */
    struct Sample
    {
        qint64 at = 0;
        /** The wall clock (ms since 1970), for «stood still … at 22:41:07» */
        qint64 wall = 0;
        /** Periods the timer missed, frames no universe got */
        int late = 0;
        qint64 gapMs = 0;
        /** Universe -> the frames it dropped (the most of them counts) */
        QHash<int, int> drops;
    };
    struct UniverseTrack
    {
        quint64 framesDone = 0;
        quint64 dropped = 0;
        bool droppedKnown = false;
        qint64 changedAt = -1;
        quint64 ticksAtChange = 0;
        /** The engine says it stands still (this look) */
        bool stalled = false;
        /** It stood still at the last look and moves again: what it dropped
         *  since that look is of its stall */
        bool stallEnded = false;
    };

    qint64 wallNow() const;
    /** $mappings: SetupProbes::mappingsPerDevice() */
    QList<SetupControllerState> controllerStates(const QHash<QString, int> &mappings, QHash<QString, qint64> *since) const;

    /* the sources (evaluate) */
    void environmentCandidates(const Readings &r, QList<Candidate> &out) const;
    void engineCandidates(const Readings &r, qint64 now, QSet<int> *stalled, QList<Candidate> &out);
    void timingCandidates(const Readings &r, qint64 now, const QSet<int> &stalled, QList<Candidate> &out);
    void cpuCandidates(const Readings &r, qint64 now, QList<Candidate> &out);
    void otherCandidates(const Readings &r, qint64 now, QList<Candidate> &out);
    void guiStalls(const Readings &r, qint64 now);

    /** The candidates on the tracks: shown, cleared, toasts, history */
    void apply(const QList<Candidate> &candidates, const Readings &r, qint64 now);
    /** The published lists from the tracks; changed() when they differ */
    void publish(const Readings *r);
    void updateWatching(const Readings &r);

    int addHistory(const Track &t);
    HistoryEntry *historyEntry(int id);
    void endHistory(int id, qint64 endedAt);

    /** The frames a second lost: its late periods and the most a universe
     *  dropped */
    static int sampleLost(const Sample &sample);
    /** "Universe 1", "Universes 1 and 2", "Universes 1, 2 and 3", "4 universes" */
    static QString universesText(QList<int> universes);
    static QString levelName(Level level);
    static QString durationText(qint64 ms);
    static QString firstSentence(const QString &text);

private:
    DtcCore *m_core;
    QTimer m_timer;
    QElapsedTimer m_elapsed;
    std::function<qint64()> m_clock;
    qint64 m_wallBase = 0;
    qint64 m_bornAt = 0;

    QHash<QString, Track> m_tracks;
    QHash<QString, Ended> m_recent;
    QList<HistoryEntry> m_history;
    int m_nextHistoryId = 1;
    int m_serial = 0;
    QSet<QString> m_hiddenKeys;

    /* the published state */
    QString m_level = QStringLiteral("ok");
    QString m_summary;
    QVariantList m_problems;
    QVariantMap m_universeProblems;
    QVariantMap m_watching;
    int m_unseen = 0;
    int m_padState = 0;
    int m_publishedSerial = 0;

    /* the opening of the show */
    qint64 m_openUntilMs = -1;
    /** Since when the check of the opening waits (monotonic ms), -1: it
     *  doesn't */
    qint64 m_openSettlingSince = -1;

    /* the engine and the timing */
    bool m_hasCounters = false;
    quint64 m_prevTicks = 0;
    quint64 m_prevLate = 0;
    quint64 m_prevSkipped = 0;
    qint64 m_ticksChangedAt = -1;
    quint64 m_lastStarts = 0;
    qint64 m_timerStartedAt = -1;
    qint64 m_reconfiguredAt = -1;
    QHash<int, UniverseTrack> m_universeTracks;
    QList<Sample> m_samples;
    /** The last judgement (its clock), and whether it hadn't looked for a while */
    qint64 m_lastEvalAt = -1;
    bool m_lookedAgain = false;
    Level m_timingLevel = Ok;
    bool m_reconfiguredFlag = false;
    /** The engine says the timer stands still (this look); it did at the
     *  last look and ticks again (its gap and periods are the stall's) */
    bool m_timerStalled = false;
    bool m_timerStallEnded = false;
    /** When the stall the engine says now began (monotonic ms: the last
     *  look at which the output moved), -1: none */
    qint64 m_engineStallSince = -1;

    /* the processor */
    bool m_cpuHigh = false;
    qint64 m_cpuHighSince = -1;
    qint64 m_cpuLowSince = -1;
    int m_lastProcessCpu = -1;
    int m_lastSystemCpu = -1;

    /* the remote control */
    bool m_remoteHadNetwork = false;

    /* what the signals of other parts said */
    bool m_autosaveFailed = false;
    QString m_autosaveError;
    qint64 m_autosaveFailedAt = -1;
    QString m_versionShow;
    QString m_versionError;
    QHash<QString, Candidate> m_reports;

    /* GUI stalls (the watchdog) */
    int m_guiStallsSeen = 0;
    qint64 m_guiLastStallSeen = 0;
    qint64 m_guiStallPendingSince = -1;

    /* hooks */
    std::function<QVariantList()> m_deviceStates;
    std::function<QVariantMap()> m_backup;
    std::function<QPair<int, int>()> m_cpuReader;
    NetworkWatcher::Snapshot m_testSnapshot;
    bool m_hasTestSnapshot = false;
};

#endif
