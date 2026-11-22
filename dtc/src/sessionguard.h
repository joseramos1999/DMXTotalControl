/*
  DMX Total Control
  sessionguard.h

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

#ifndef SESSIONGUARD_H
#define SESSIONGUARD_H

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include <functional>

class SingleInstance;
class QProcessEnvironment;

/**
 * Parte 2 · 2 «Tras un cierre inesperado»: how a session ends and what it
 * was doing when it ended, kept in the settings (the "markers", each write
 * synced at once), so that the next start knows:
 *
 * - session/running: the session hasn't ended cleanly (yet);
 * - session/starting: from the single-instance lock until the window is
 *   shown (two crashes in a row there: a safe start);
 * - session/opening (+ openingFile, openingShow, openingCopy): a show (or a
 *   recovery copy) is being opened, until 10 s after it opened;
 * - session/resuming: «Volver a lo que sonaba» runs, and 10 s after it;
 * - session/closing: the program closes (aboutToQuit);
 * - session/endedBy: "windows" (Windows asked to end the session, cleared
 *   after 30 s when it didn't) or "update" (the installer of an update was
 *   started: a clean end);
 * - session/log, startedAt, pid: that session's log, its start, its process;
 * - session/restartedAt: when the guardian last started the program again.
 *
 * Only the program that holds the single-instance lock writes them
 * (begin()): never a launch that hands its show over or gives up (w4b: no
 * launch runs without the lock any more, SingleInstance::startOrHandOver),
 * nor the screenshots. Without begin() (the tests) DtcCore keeps the old
 * marker session/running by itself.
 *
 * The guardian («dmxtotalcontrol.exe --guard <pid>», started by that
 * program; no window, never in the screenshots nor the tests) waits for the
 * program to end, reads its exit code (a fault the crash filter can't see
 * too: a fail-fast, a stack overflow, the Task Manager), adds «ended with
 * 0x…» to that session's log and starts it again with --after-fault (the
 * program and that option only) when the guard allows: the session lasted
 * 60 s or more, it wasn't starting, opening a show, bringing back what
 * played nor closing, Windows didn't end it, no update, and it wasn't started
 * again in the 10 minutes before.
 *
 * What a crash leaves that is never offered again goes aside, never deleted:
 * <AppLocalData>/autosave/apartadas (recovery copies) and live/apartadas
 * (live snapshots), each for 30 days at most and the 20 newest.
 */
class SessionGuard
{
public:
    /** Unset: nobody began (the tests: DtcCore keeps session/running by
     *  itself). Active: the program that holds the lock writes the markers.
     *  Off: a screenshot (or a test whose lock isn't held: w4b, no real
     *  launch runs without the lock any more), nothing is written.
     *  Simulated: the developer options of the screenshots, a session before
     *  made up, nothing written */
    enum Mode { Unset, Active, Off, Simulated };

    /** What the session before left in the markers */
    struct Previous
    {
        /** It ran with these markers (a session of this version or later) */
        bool known = false;
        /** It didn't end cleanly (session/running) */
        bool unclean = false;
        bool starting = false;
        bool opening = false;
        /** The file it was opening (a show, or a recovery copy) */
        QString openingFile;
        /** The show that file is of ("" untitled) */
        QString openingShow;
        /** That file was a recovery copy (of this program's data folder) */
        bool openingCopy = false;
        bool resuming = false;
        bool closing = false;
        /** "windows", "update" or empty */
        QString endedBy;
        /** Its session log */
        QString log;
        /** Its start (ms since 1970), its process */
        qint64 startedAt = 0;
        qint64 pid = 0;
        /** It was started again by the guardian */
        bool afterFault = false;
        /** When the guardian last started the program again (0: never) */
        qint64 restartedAt = 0;
        /** The crashes while starting in a row before it, and while opening
         *  the same file (that file) */
        int startingCrashes = 0;
        int openingCrashes = 0;
        QString openingCrashesFile;
        /** (w2fix) The show stop was on when it ended, and the show open
         *  then (session/showStop, showStopShow: its own, not what a live
         *  snapshot held from the session before it says) */
        bool showStop = false;
        QString showStopShow;
    };

    /** How the session before ended */
    struct End
    {
        /** "clean", "update" (closed for an update: a clean end), "windows"
         *  (Windows ended it), "fault" (the crash filter's line, or a fault
         *  code the guardian saw), "silent" (nobody closed it: a power cut,
         *  the Task Manager, Windows before the program heard it) */
        QString kind = QStringLiteral("clean");
        /** The FAULT, ABORT or TERMINATE line, or the guardian's */
        QString line;
        /** The exit or exception code, "0xC0000005", when known */
        QString code;
        /** When its log wrote its last line (invalid without one) */
        QDateTime lastAt;
    };

    /*********************************************************************
     * The session
     *********************************************************************/
    /** The markers as the session before left them (nothing is written) */
    static Previous readPrevious();

    /** The program starts: with the lock held by $lock, what the session
     *  before left is read (previous()) and the markers of this one are
     *  written (running, starting, its log $logFile, its start and process,
     *  --after-fault). Without the lock ($lock null or not holding it):
     *  nothing is written now nor later (Off). @return whether it is Active */
    static bool begin(const SingleInstance *lock, const QString &logFile, bool afterFault);
    /** The screenshots of the developer options: $previous as the session
     *  before, nothing written; $safeStart its level */
    static void simulate(const Previous &previous, int safeStart = 0);
    static Mode mode();
    static bool active() { return mode() == Active; }
    /** The session before (begin, simulate; empty otherwise) */
    static Previous previous();
    /** This session was started again by the guardian */
    static bool afterFault();
    /** A safe start: 1 after two crashes in a row while starting (the last
     *  show isn't opened), 2 after three (nor the user's fixture folder) */
    static int safeStart();
    /** The unclean ends in a row while opening the file the session before
     *  was opening (this one included), 0 when it wasn't opening */
    static int openingCrashes();

    /** The markers (nothing unless Active) */
    static void setStarting(bool starting);
    static void setOpening(const QString &file, const QString &show, bool copy);
    static void clearOpening();
    static void setResuming(bool resuming);
    static void setClosing();
    /** "windows", "update"; empty: none. "update" is never replaced by
     *  "windows" (the installer closes the program as Windows would) */
    static void setEndedBy(const QString &reason);
    static QString endedBy();
    /** Windows asks to end the session: "windows" (not over "update") */
    static void windowsEnding();
    /** (w2fix) How the end Windows asked for went (WM_ENDSESSION): $ending,
     *  it ends now ("windows" again: one that ends long after it asked);
     *  else it was cancelled: "windows" goes at once (a close by the user
     *  right after is a clean one) */
    static void endSessionAnswered(bool ending);
    /** (w2fix) The show stop on or off ($show: the show open), for the next
     *  start (nothing unless Active) */
    static void setShowStop(bool on, const QString &show);
    /** The end of main(), the program closed cleanly: session/running goes
     *  (not when Windows ends the session: the snapshot of what played stays
     *  and is offered at the next start), the guardian is told to go */
    static void endClean();
    /** Windows ends this session (endedBy "windows"): the snapshot of what
     *  plays stays on the disk at the end */
    static bool windowsEnds();

    /*********************************************************************
     * How it ended (pure)
     *********************************************************************/
    /** What an exit code says: kind "normal" (0), "fault" (an exception
     *  code, abort, a fail-fast), "killed" (another program ended it: the
     *  Task Manager, Ctrl+C, a debugger), "other"; and its name */
    struct ExitCode
    {
        QString kind;
        QString name;
    };
    static ExitCode classifyExitCode(quint32 code);
    /** "0xC0000005" */
    static QString hex(quint32 code);

    /** The end of the session before from its markers and the end of its
     *  log ($lines; $started: the date it started, for the times) */
    static End classifyEnd(const Previous &previous, const QStringList &lines, const QDate &started = QDate());
    /** The same, its log read (the last 200 lines) */
    static End readEnd(const Previous &previous);

    /** The rest of the start is decided with these (StartupState): what was
     *  being brought back when it closed goes aside (case C) */
    static bool snapshotGoesAside(const Previous &previous, const End &end);
    /** ... and the recovery copy it was opening (case B) */
    static bool copyGoesAside(const Previous &previous, const End &end);

    /*********************************************************************
     * The guardian
     *********************************************************************/
    /** What the guardian knows once the program ended */
    struct GuardInput
    {
        quint32 exitCode = 0;
        /** The markers are still of the session it guarded (no new one began) */
        bool sameSession = true;
        /** session/running still on: not a clean end */
        bool running = true;
        bool starting = false;
        bool opening = false;
        bool resuming = false;
        bool closing = false;
        QString endedBy;
        qint64 startedAt = 0;
        qint64 nowMs = 0;
        /** When it last started the program again (0: never) */
        qint64 restartedAt = 0;
        /** «Volver a abrir el programa tras un fallo» (crash/restartAfterFault) */
        bool restartOption = true;
    };
    struct GuardDecision
    {
        /** A line for the session log («ended with 0x… (…); …») */
        bool appendLine = false;
        QString line;
        /** The line is a fault (F) or not (W) */
        bool fault = false;
        /** Start the program again (--after-fault) */
        bool restart = false;
        /** Why (not) */
        QString reason;
    };
    /** At least this long a session ran to be started again, ms */
    static constexpr qint64 kMinUptimeMs = 60000;
    /** Never started again twice within this, ms */
    static constexpr qint64 kRestartGapMs = 10LL * 60 * 1000;
    static GuardDecision decideGuard(const GuardInput &input);

    /** main() with --guard <pid>: the guardian (Windows; no window, no
     *  settings of its own written but restartedAt). @return its exit code */
    static int runGuardian(int argc, char *argv[]);
    /** The program that holds the lock starts its guardian (Active only).
     *  $scaleSetHere: main() put QT_SCALE_FACTOR (the size of Options): the
     *  guardian, and the program it starts again, go without it (that one
     *  takes the size saved then) */
    static bool startGuardian(bool scaleSetHere = false);
    /** (w2fix) The environment the guardian is started with */
    static QProcessEnvironment guardianEnvironment(bool scaleSetHere);
    /** ... and tells it to go (a clean end, an update about to install) */
    static void stopGuardian();

    /*********************************************************************
     * Aside, never deleted (autosave/apartadas, live/apartadas)
     *********************************************************************/
    /** <AppLocalData> (the recovery copies, the logs, live/) */
    static QString dataFolder();
    static QString asideCopiesFolder();
    /** (w2fix) $file is a recovery copy of the program: <data>/autosave.qxw,
     *  a .qxw of <data>/autosave or of autosave/apartadas (never a show the
     *  user saved somewhere under <data>) */
    static bool isRecoveryCopyFile(const QString &file);
    /** A recovery copy (with the file that names its show) goes aside:
     *  @return where it is now, empty when it couldn't be moved (or isn't
     *  a recovery copy: isRecoveryCopyFile) */
    static QString putCopyAside(const QString &copy);
    /** The live snapshot of $liveFolder goes aside (both of its files, into
     *  $liveFolder/apartadas). @return where they are */
    static QStringList putSnapshotAside(const QString &liveFolder);
    /** The 20 newest kept, none put aside more than 30 days ago. @return how
     *  many went */
    static int pruneAside(const QString &folder, int maxDays = 30, int maxKept = 20);
    /** The copies put aside, the newest first: [{ file, show (its path, ""
     *  untitled), title, time (QDateTime of the copy), asideAt }] */
    static QVariantList asideCopies();
    /** A show was saved: its copies put aside go. @return how many */
    static int removeAsideCopiesOf(const QString &show);

    /** Tests: back to Unset; the clock (ms since 1970) */
    static void resetForTest();
    static void setClockForTest(const std::function<qint64()> &now);
    static qint64 now();
};

#endif
