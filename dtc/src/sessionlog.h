/*
  DMX Total Control
  sessionlog.h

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

#ifndef SESSIONLOG_H
#define SESSIONLOG_H

#include <QDateTime>
#include <QLoggingCategory>
#include <QString>
#include <QStringList>

/** What the program does, for the session log: one line per event (a show
 *  opened, saved, Stop all, Blackout, the special effects armed...), in
 *  English: qCInfo(lcDtc) << "..." (warnings with qCWarning) */
Q_DECLARE_LOGGING_CATEGORY(lcDtc)

/**
 * The session log: one file per session in <AppLocalData>/logs
 * (session-yyyy-MM-dd_HH-mm-ss.txt, UTF-8, CRLF), for whoever fixes a
 * fault: the Qt messages of the engine, the plugins and the QML (info and
 * above; debug too with DTC_LOG_DEBUG=1) and the events of category "dtc".
 * Lines: "23:41:07.512 W G [category] text" (local time, level D I W C F,
 * thread: G the GUI, else its id).
 *
 * Only the program that holds the single-instance lock writes one (see
 * main): a launch that hands its show over logs to the debugger only.
 *
 * Never blocks who logs: the message handler formats the line into a ring
 * of fixed slots without a lock (a full ring drops the line and counts it)
 * and a thread «dtc-log» writes them, so the master timer, the universes,
 * the DMX USB and MIDI threads never wait for the disk. The same line more
 * than 20 times in 10 s is summarised; at 20 MB only warnings and above are
 * written, at 25 MB nothing more but faults. At start the 20 newest
 * sessions are kept (none older than 60 days, but the one before this
 * one). Never in it: the PIN of the
 * remote control, the GDTF-Share account, the names of Wi-Fi networks.
 */
class SessionLog
{
public:
    /** The file log in $folder (made if needed), after the rotation; the
     *  files in $keep and the newest log there (the session before this
     *  one) are never deleted. The handler chains to the one before
     *  (stderr, the debugger). @return false when no file can be written
     *  there (then nothing is installed) */
    static bool install(const QString &folder, const QStringList &keep = QStringList());
    static bool installed();
    /** The file of this session, empty when none */
    static QString fileName();

    /** Waits up to $timeoutMs for the lines logged so far to be written */
    static bool flush(int timeoutMs = 2000);
    /** The last line («clean exit»), then the writer ends and the handler
     *  before comes back. Nothing after it reaches the file */
    static void end(int exitCode = 0);

    /** For a fault (the crash filter, qFatal), on the thread at fault: the
     *  lines not written yet, then $text (one line, without its end) at once
     *  and flushed to the disk. No lock, no heap */
    static void writeNow(const char *text, int length);

    /** The lines dropped because the ring was full (the disk couldn't keep up) */
    static quint64 droppedLines();

    /** Keeps the $keepCount newest session logs of $folder, none older than
     *  $maxDays (by its last write), never the files in $keep */
    static void rotate(const QString &folder, int keepCount, int maxDays,
                       const QStringList &keep, const QDateTime &now);

    /** The first lines of a log: the program, Qt, Windows, the computer
     *  (no user or computer name) */
    static QStringList systemLines();

    /** The last $count lines of a log file (its end read, not all of it) */
    static QStringList lastLines(const QString &file, int count);

    /** How a session ended, from the end of its log */
    enum EndKind { EndClean, EndFault, EndWindows, EndSilent };
    struct End
    {
        EndKind kind = EndSilent;
        /** The FAULT, ABORT or TERMINATE line, for EndFault */
        QString line;
        /** When its last line was written (invalid without one) */
        QDateTime lastAt;
    };
    /** $lines: the end of the log of a session that started on $started;
     *  $endedBy: "windows" when Windows ended it (session/endedBy) */
    static End classifyEnd(const QStringList &lines, const QString &endedBy, const QDate &started = QDate());
    /** The same on a log file (its date from its name) */
    static End classifyFile(const QString &file, const QString &endedBy);

    /** Tests: other sizes for "warnings only" and "full"; 0 0 for the real ones */
    static void setLimitsForTest(qint64 warningsOnlyBytes, qint64 fullBytes);
    /** Tests: the writer leaves the lines in the ring (writeNow, a full ring) */
    static void setWriterPausedForTest(bool paused);
    /** Tests: the writer stops once it took $afterLines lines from the ring,
     *  before it writes them (-1: it goes on); writerStalledForTest() says
     *  when it stopped */
    static void setWriterStallForTest(int afterLines);
    static bool writerStalledForTest();
};

#endif
