/*
  DMX Total Control
  sessionguard.cpp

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

#include <QCoreApplication>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QFileInfo>
#include <QSettings>
#include <QProcess>
#include <QHash>
#include <QFile>
#include <QDir>

#include <algorithm>
#include <string>

#include "sessionguard.h"
#include "showversions.h"
#include "singleinstance.h"
#include "crashfilter.h"
#include "livesnapshot.h"
#include "sessionlog.h"
#include "dtcpaths.h"
#include "qlcconfig.h"

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#endif

namespace
{

/* the markers (QSettings: the registry on Windows) */
const char *const KRunning = "session/running";
const char *const KStarting = "session/starting";
const char *const KOpening = "session/opening";
const char *const KOpeningFile = "session/openingFile";
const char *const KOpeningShow = "session/openingShow";
const char *const KOpeningCopy = "session/openingCopy";
const char *const KResuming = "session/resuming";
const char *const KClosing = "session/closing";
const char *const KEndedBy = "session/endedBy";
const char *const KLog = "session/log";
const char *const KStartedAt = "session/startedAt";
const char *const KPid = "session/pid";
const char *const KAfterFault = "session/afterFault";
const char *const KRestartedAt = "session/restartedAt";
const char *const KStartingCrashes = "session/startingCrashes";
const char *const KOpeningCrashes = "session/openingCrashes";
const char *const KOpeningCrashesFile = "session/openingCrashesFile";
/* (w2fix) the show stop of this session, and its show */
const char *const KShowStop = "session/showStop";
const char *const KShowStopShow = "session/showStopShow";
/* «Volver a abrir el programa tras un fallo» (on by default) */
const char *const KRestartOption = "crash/restartAfterFault";

struct State
{
    SessionGuard::Mode mode = SessionGuard::Unset;
    SessionGuard::Previous previous;
    bool afterFault = false;
    int safeStart = 0;
    int openingCrashes = 0;
    QString endedBy;
    std::function<qint64()> clock;
#if defined(Q_OS_WIN)
    HANDLE guardStop = nullptr;
#endif
};

State &state()
{
    static State s;
    return s;
}

/* A file as one key, however its path is written (as DtcCore keeps them) */
QString fileKey(const QString &path)
{
    if (path.isEmpty())
        return QString();
    const QString key = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
#ifdef Q_OS_WIN
    return key.toCaseFolded();
#else
    return key;
#endif
}

/* One marker written at once (only by the program that holds the lock) */
void writeMarker(const char *key, const QVariant &value)
{
    if (state().mode != SessionGuard::Active)
        return;
    QSettings settings;
    settings.setValue(QLatin1String(key), value);
    settings.sync();
}

void removeMarker(const char *key)
{
    if (state().mode != SessionGuard::Active)
        return;
    QSettings settings;
    settings.remove(QLatin1String(key));
    settings.sync();
}

/* The time a file was put aside, from its name ("…-2026-11-21_23-41-07"),
 * else its last write */
QDateTime asideTime(const QFileInfo &file)
{
    static const QRegularExpression stamp(QStringLiteral("(\\d{4}-\\d\\d-\\d\\d_\\d\\d-\\d\\d-\\d\\d)"));
    QRegularExpressionMatchIterator it = stamp.globalMatch(file.fileName());
    QString last;
    while (it.hasNext())
        last = it.next().captured(1);
    const QDateTime time = QDateTime::fromString(last, QStringLiteral("yyyy-MM-dd_HH-mm-ss"));
    return time.isValid() ? time : file.lastModified();
}

/* What goes together aside: a copy and the file that names its show, the
 * two files of a live snapshot */
QString unitOf(const QString &name)
{
    QString unit = name;
    if (unit.endsWith(QLatin1String(".path")))
        unit.chop(5);
    // (Parte 2 · 3a: the file that says a copy is of a version open)
    if (unit.endsWith(QLatin1String(".version")))
        unit.chop(8);
    if (unit.endsWith(QLatin1String("-a.dtc")) || unit.endsWith(QLatin1String("-b.dtc")))
        unit.chop(6);
    return unit;
}

/* $from moved to $to (a copy then the original removed when it can't be
 * renamed: another volume) */
bool moveFile(const QString &from, const QString &to)
{
    if (QFile::rename(from, to))
        return true;
    if (QFile::copy(from, to) == false)
        return false;
    QFile::remove(from);
    return true;
}

/* "-2026-11-21_23-41-07" now */
QString stampNow()
{
    return QDateTime::fromMSecsSinceEpoch(SessionGuard::now()).toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss"));
}

#if defined(Q_OS_WIN)
/* The event that tells the guardian of $pid to go */
std::wstring guardEventName(quint64 pid)
{
    return (QStringLiteral("Local\\DMXTotalControl-guard-%1").arg(pid)).toStdWString();
}

/* The guardian's hidden window: Windows ending the session, an installer
 * closing the programs (Restart Manager) close it too */
bool s_guardEnding = false;

LRESULT CALLBACK guardWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_QUERYENDSESSION:
        return TRUE;
    case WM_ENDSESSION:
        if (wParam != 0)
            s_guardEnding = true;
        return 0;
    case WM_CLOSE:
        s_guardEnding = true;
        return 0;
    default:
        break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
#endif

/* The guardian's line, at the end of the log of the session it guarded */
void appendGuardLine(const QString &log, const QString &text, bool fault)
{
    if (log.isEmpty() || QFileInfo::exists(log) == false)
        return;
    QFile file(log);
    if (file.open(QIODevice::WriteOnly | QIODevice::Append) == false)
        return;
    const QString line = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")) +
                         (fault ? QStringLiteral(" F guard [guard] ") : QStringLiteral(" W guard [guard] ")) + text;
    file.write(line.toUtf8() + "\r\n");
}

} // namespace

/*********************************************************************
 * The session
 *********************************************************************/

qint64 SessionGuard::now()
{
    return state().clock ? state().clock() : QDateTime::currentMSecsSinceEpoch();
}

void SessionGuard::setClockForTest(const std::function<qint64()> &now)
{
    state().clock = now;
}

void SessionGuard::resetForTest()
{
    stopGuardian();
    State &s = state();
    s.mode = Unset;
    s.previous = Previous();
    s.afterFault = false;
    s.safeStart = 0;
    s.openingCrashes = 0;
    s.endedBy.clear();
    s.clock = nullptr;
}

SessionGuard::Previous SessionGuard::readPrevious()
{
    QSettings settings;
    Previous p;
    p.known = settings.contains(QLatin1String(KStartedAt));
    p.unclean = settings.value(QLatin1String(KRunning), false).toBool();
    p.starting = settings.value(QLatin1String(KStarting), false).toBool();
    p.opening = settings.value(QLatin1String(KOpening), false).toBool();
    p.openingFile = settings.value(QLatin1String(KOpeningFile)).toString();
    p.openingShow = settings.value(QLatin1String(KOpeningShow)).toString();
    p.openingCopy = settings.value(QLatin1String(KOpeningCopy), false).toBool();
    p.resuming = settings.value(QLatin1String(KResuming), false).toBool();
    p.closing = settings.value(QLatin1String(KClosing), false).toBool();
    p.endedBy = settings.value(QLatin1String(KEndedBy)).toString();
    p.log = settings.value(QLatin1String(KLog)).toString();
    p.startedAt = settings.value(QLatin1String(KStartedAt), 0).toLongLong();
    p.pid = settings.value(QLatin1String(KPid), 0).toLongLong();
    p.afterFault = settings.value(QLatin1String(KAfterFault), false).toBool();
    p.restartedAt = settings.value(QLatin1String(KRestartedAt), 0).toLongLong();
    p.startingCrashes = settings.value(QLatin1String(KStartingCrashes), 0).toInt();
    p.openingCrashes = settings.value(QLatin1String(KOpeningCrashes), 0).toInt();
    p.openingCrashesFile = settings.value(QLatin1String(KOpeningCrashesFile)).toString();
    p.showStop = settings.value(QLatin1String(KShowStop), false).toBool();
    p.showStopShow = settings.value(QLatin1String(KShowStopShow)).toString();
    return p;
}

bool SessionGuard::begin(const SingleInstance *lock, const QString &logFile, bool afterFault)
{
    State &s = state();
    if (lock == nullptr || lock->holdsLock() == false)
    {
        // (a screenshot, or a test without the lock: the program that holds
        // it writes them. w4b: no real launch runs without it any more)
        s.mode = Off;
        s.previous = Previous();
        s.safeStart = 0;
        s.openingCrashes = 0;
        return false;
    }

    // what the session before left, before anything of this one is written
    const Previous p = readPrevious();
    s.previous = p;
    s.afterFault = afterFault;
    // the crashes in a row while starting: a safe start after two, and also
    // without the user's fixture folder after three
    const int startingCrashes = p.unclean && p.starting ? p.startingCrashes + 1 : 0;
    s.safeStart = startingCrashes >= 3 ? 2 : startingCrashes >= 2 ? 1 : 0;
    // the unclean ends in a row while opening the same file
    if (p.unclean && p.opening && p.openingFile.isEmpty() == false)
        s.openingCrashes = fileKey(p.openingCrashesFile) == fileKey(p.openingFile) ? p.openingCrashes + 1 : 1;
    else
        s.openingCrashes = 0;
    s.endedBy.clear();

    s.mode = Active;
    QSettings settings;
    settings.setValue(QLatin1String(KRunning), true);
    settings.setValue(QLatin1String(KStarting), true);
    settings.setValue(QLatin1String(KOpening), false);
    settings.remove(QLatin1String(KOpeningFile));
    settings.remove(QLatin1String(KOpeningShow));
    settings.remove(QLatin1String(KOpeningCopy));
    settings.setValue(QLatin1String(KResuming), false);
    settings.setValue(QLatin1String(KClosing), false);
    settings.remove(QLatin1String(KEndedBy));
    settings.setValue(QLatin1String(KLog), logFile);
    settings.setValue(QLatin1String(KStartedAt), now());
    settings.setValue(QLatin1String(KPid), QCoreApplication::applicationPid());
    settings.setValue(QLatin1String(KAfterFault), afterFault);
    settings.setValue(QLatin1String(KShowStop), false);
    settings.remove(QLatin1String(KShowStopShow));
    settings.setValue(QLatin1String(KStartingCrashes), startingCrashes);
    if (s.openingCrashes > 0)
    {
        settings.setValue(QLatin1String(KOpeningCrashes), s.openingCrashes);
        settings.setValue(QLatin1String(KOpeningCrashesFile), p.openingFile);
    }
    else
    {
        settings.remove(QLatin1String(KOpeningCrashes));
        settings.remove(QLatin1String(KOpeningCrashesFile));
    }
    settings.sync();
    return true;
}

void SessionGuard::simulate(const Previous &previous, int safeStart)
{
    State &s = state();
    s.mode = Simulated;
    s.previous = previous;
    s.safeStart = qBound(0, safeStart, 2);
    s.openingCrashes = previous.unclean && previous.opening ? qMax(1, previous.openingCrashes + 1) : 0;
}

SessionGuard::Mode SessionGuard::mode()
{
    return state().mode;
}

SessionGuard::Previous SessionGuard::previous()
{
    return state().previous;
}

bool SessionGuard::afterFault()
{
    return state().afterFault;
}

int SessionGuard::safeStart()
{
    return state().safeStart;
}

int SessionGuard::openingCrashes()
{
    return state().openingCrashes;
}

void SessionGuard::setStarting(bool starting)
{
    writeMarker(KStarting, starting);
}

void SessionGuard::setOpening(const QString &file, const QString &show, bool copy)
{
    if (state().mode != Active)
        return;
    QSettings settings;
    settings.setValue(QLatin1String(KOpeningFile), file);
    settings.setValue(QLatin1String(KOpeningShow), show);
    settings.setValue(QLatin1String(KOpeningCopy), copy);
    settings.setValue(QLatin1String(KOpening), true);
    settings.sync();
}

void SessionGuard::clearOpening()
{
    writeMarker(KOpening, false);
}

void SessionGuard::setResuming(bool resuming)
{
    writeMarker(KResuming, resuming);
}

void SessionGuard::setClosing()
{
    writeMarker(KClosing, true);
}

void SessionGuard::setEndedBy(const QString &reason)
{
    State &s = state();
    if (s.mode != Active)
        return;
    s.endedBy = reason;
    if (reason.isEmpty())
        removeMarker(KEndedBy);
    else
        writeMarker(KEndedBy, reason);
}

QString SessionGuard::endedBy()
{
    return state().endedBy;
}

void SessionGuard::windowsEnding()
{
    if (state().endedBy == QLatin1String("update"))
        return;
    setEndedBy(QStringLiteral("windows"));
}

void SessionGuard::endSessionAnswered(bool ending)
{
    if (ending)
    {
        windowsEnding();
        return;
    }
    // (another program said no, or the user cancelled: what comes next is
    // a session as any other, and a close by the user a clean one)
    if (state().mode == Active && state().endedBy == QLatin1String("windows"))
    {
        qCInfo(lcDtc) << "Windows did not end the session";
        setEndedBy(QString());
    }
}

void SessionGuard::setShowStop(bool on, const QString &show)
{
    if (state().mode != Active)
        return;
    QSettings settings;
    settings.setValue(QLatin1String(KShowStop), on);
    if (on)
        settings.setValue(QLatin1String(KShowStopShow), show);
    else
        settings.remove(QLatin1String(KShowStopShow));
    settings.sync();
}

bool SessionGuard::windowsEnds()
{
    return state().mode == Active && state().endedBy == QLatin1String("windows");
}

void SessionGuard::endClean()
{
    if (state().mode != Active)
        return;
    stopGuardian();
    // (Windows ends the session: as it would after a crash, what played is
    // offered at the next start)
    if (windowsEnds())
        return;
    QSettings settings;
    settings.setValue(QLatin1String(KRunning), false);
    settings.setValue(QLatin1String(KStarting), false);
    settings.setValue(QLatin1String(KOpening), false);
    settings.setValue(QLatin1String(KResuming), false);
    settings.sync();
}

/*********************************************************************
 * How it ended
 *********************************************************************/

QString SessionGuard::hex(quint32 code)
{
    return QStringLiteral("0x") + QString::number(code, 16).rightJustified(8, QLatin1Char('0')).toUpper();
}

SessionGuard::ExitCode SessionGuard::classifyExitCode(quint32 code)
{
    ExitCode e;
    e.name = QString::fromLatin1(CrashFilter::codeName(code));
    switch (code)
    {
    case 0:
        e.kind = QStringLiteral("normal");
        return e;
    // the Task Manager (End process), Ctrl+C or the console closed, a debugger
    case 1:
    case 0xC000013A:
    case 0x40010004:
        e.kind = QStringLiteral("killed");
        return e;
    // abort(), qFatal (STATUS_FATAL_APP_EXIT), the guard page, misalignment,
    // a breakpoint left in, a C++ exception nobody caught
    case 3:
    case 0x40000015:
    case 0x80000001:
    case 0x80000002:
    case 0x80000003:
    case 0xE06D7363:
    case 0x20474343:
        e.kind = QStringLiteral("fault");
        return e;
    default:
        break;
    }
    // every error status of Windows: an access violation, a stack overflow,
    // a heap corruption or fail-fast (the crash filter never sees those two)
    e.kind = (code & 0xF0000000u) == 0xC0000000u ? QStringLiteral("fault") : QStringLiteral("other");
    return e;
}

SessionGuard::End SessionGuard::classifyEnd(const Previous &previous, const QStringList &lines, const QDate &started)
{
    End end;
    const SessionLog::End log = SessionLog::classifyEnd(lines, previous.endedBy, started);
    end.lastAt = log.lastAt;
    if (previous.unclean == false)
    {
        end.kind = QStringLiteral("clean");
        return end;
    }
    if (previous.endedBy == QLatin1String("update"))
    {
        end.kind = QStringLiteral("update");
        return end;
    }

    // the guardian's line: the exit code (a fault the filter can't see too)
    static const QRegularExpression guard(QStringLiteral("\\[guard\\] ended with (0x[0-9A-Fa-f]{8})"));
    QString guardLine;
    quint32 guardCode = 0;
    for (const QString &line : lines)
    {
        const QRegularExpressionMatch match = guard.match(line);
        if (match.hasMatch())
        {
            guardLine = line;
            guardCode = match.captured(1).mid(2).toUInt(nullptr, 16);
        }
    }

    if (previous.endedBy == QLatin1String("windows"))
    {
        end.kind = QStringLiteral("windows");
    }
    else if (log.kind == SessionLog::EndFault)
    {
        end.kind = QStringLiteral("fault");
        end.line = log.line;
        static const QRegularExpression code(QStringLiteral("(0x[0-9A-Fa-f]{8})"));
        const QRegularExpressionMatch match = code.match(log.line);
        end.code = match.hasMatch() ? QStringLiteral("0x") + match.captured(1).mid(2).toUpper()
                 : guardLine.isEmpty() ? QString() : hex(guardCode);
    }
    else if (guardLine.isEmpty() == false && classifyExitCode(guardCode).kind == QLatin1String("fault"))
    {
        end.kind = QStringLiteral("fault");
        end.line = guardLine;
        end.code = hex(guardCode);
    }
    else
    {
        end.kind = QStringLiteral("silent");
        if (guardLine.isEmpty() == false)
            end.code = hex(guardCode);
    }
    return end;
}

SessionGuard::End SessionGuard::readEnd(const Previous &previous)
{
    if (previous.unclean == false || previous.log.isEmpty())
        return classifyEnd(previous, QStringList());
    // session-yyyy-MM-dd_HH-mm-ss.txt
    const QDate started = QDate::fromString(QFileInfo(previous.log).fileName().mid(8, 10), QStringLiteral("yyyy-MM-dd"));
    return classifyEnd(previous, SessionLog::lastLines(previous.log, 200), started);
}

bool SessionGuard::snapshotGoesAside(const Previous &previous, const End &end)
{
    return previous.unclean && previous.resuming && end.kind != QLatin1String("update");
}

bool SessionGuard::copyGoesAside(const Previous &previous, const End &end)
{
    return previous.unclean && previous.opening && previous.openingCopy && previous.openingFile.isEmpty() == false &&
           end.kind != QLatin1String("update");
}

/*********************************************************************
 * The guardian
 *********************************************************************/

SessionGuard::GuardDecision SessionGuard::decideGuard(const GuardInput &in)
{
    GuardDecision d;
    // (a new session took the markers, or the program ended cleanly)
    if (in.sameSession == false)
    {
        d.reason = QStringLiteral("another session began");
        return d;
    }
    if (in.running == false)
    {
        d.reason = QStringLiteral("a clean end");
        return d;
    }

    const ExitCode exit = classifyExitCode(in.exitCode);
    d.appendLine = true;
    d.fault = exit.kind == QLatin1String("fault");
    QString why;
    if (in.endedBy == QLatin1String("update"))
        why = QStringLiteral("closed for an update");
    else if (in.endedBy == QLatin1String("windows"))
        why = QStringLiteral("Windows ended the session");
    else if (d.fault == false)
        why = QStringLiteral("not a fault");
    else if (in.restartOption == false)
        why = QStringLiteral("the option is off");
    else if (in.nowMs - in.startedAt < kMinUptimeMs)
        why = QStringLiteral("the session lasted less than 60 s");
    else if (in.starting)
        why = QStringLiteral("it was starting");
    else if (in.opening)
        why = QStringLiteral("it was opening a show");
    else if (in.resuming)
        why = QStringLiteral("it was bringing back what was playing");
    else if (in.closing)
        why = QStringLiteral("it was closing");
    else if (in.restartedAt > 0 && in.nowMs - in.restartedAt < kRestartGapMs)
        why = QStringLiteral("it was started again less than 10 minutes ago");
    d.restart = why.isEmpty();
    d.reason = d.restart ? QStringLiteral("started again") : QStringLiteral("not started again: ") + why;
    d.line = QStringLiteral("ended with %1 (%2); %3").arg(hex(in.exitCode), exit.name, d.reason);
    return d;
}

int SessionGuard::runGuardian(int argc, char *argv[])
{
#if defined(Q_OS_WIN)
    const quint64 pid = argc >= 3 ? QByteArray(argv[2]).toULongLong() : 0;
    if (pid == 0)
        return 2;
    HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, DWORD(pid));
    if (process == nullptr)
        return 3;

    // (Parte 2 · prueba, w7: the guardian of a test copy is given its
    // --profile: the markers in its settings, the program started again
    // with it. Before any QSettings)
    DtcPaths::useProfile(DtcPaths::profileFromArguments(argc, argv));
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("DMXTotalControl"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("dmxtotalcontrol.org"));
    QCoreApplication::setApplicationName(QStringLiteral(APPNAME));
    const QString program = QCoreApplication::applicationFilePath();

    // the same program (a process number given again to another one is not
    // watched), and the session it began
    wchar_t image[1024];
    DWORD length = DWORD(sizeof(image) / sizeof(image[0]));
    const bool same = QueryFullProcessImageNameW(process, 0, image, &length) &&
                      fileKey(QString::fromWCharArray(image, int(length))) == fileKey(program);
    QSettings before;
    if (same == false || quint64(before.value(QLatin1String(KPid), 0).toLongLong()) != pid)
    {
        CloseHandle(process);
        return 4;
    }
    const QString log = before.value(QLatin1String(KLog)).toString();
    const qint64 startedAt = before.value(QLatin1String(KStartedAt), 0).toLongLong();

    // told to go (a clean end, an update), or the process ends; a hidden
    // window for Windows ending the session and the installers
    HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, guardEventName(pid).c_str());
    WNDCLASSW windowClass = {};
    windowClass.lpfnWndProc = guardWindowProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = L"DMXTotalControlGuard";
    RegisterClassW(&windowClass);
    HWND window = CreateWindowExW(0, windowClass.lpszClassName, L"DMX Total Control", WS_OVERLAPPED,
                                  0, 0, 0, 0, nullptr, nullptr, windowClass.hInstance, nullptr);
    bool ended = false;
    while (s_guardEnding == false)
    {
        HANDLE handles[2] = { process, stop };
        const DWORD count = stop != nullptr ? 2 : 1;
        const DWORD result = MsgWaitForMultipleObjects(count, handles, FALSE, INFINITE, QS_ALLINPUT);
        if (result == WAIT_OBJECT_0)
        {
            ended = true;
            break;
        }
        if (result == WAIT_OBJECT_0 + 1 && count == 2)
            break;
        if (result == WAIT_FAILED)
            break;
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    if (window != nullptr)
        DestroyWindow(window);
    if (stop != nullptr)
        CloseHandle(stop);
    if (ended == false)
    {
        CloseHandle(process);
        return 0;
    }

    DWORD exitCode = 0;
    GetExitCodeProcess(process, &exitCode);
    CloseHandle(process);

    // the markers as the program left them
    QSettings after;
    GuardInput in;
    in.exitCode = quint32(exitCode);
    in.sameSession = quint64(after.value(QLatin1String(KPid), 0).toLongLong()) == pid;
    in.running = after.value(QLatin1String(KRunning), false).toBool();
    in.starting = after.value(QLatin1String(KStarting), false).toBool();
    in.opening = after.value(QLatin1String(KOpening), false).toBool();
    in.resuming = after.value(QLatin1String(KResuming), false).toBool();
    in.closing = after.value(QLatin1String(KClosing), false).toBool();
    in.endedBy = after.value(QLatin1String(KEndedBy)).toString();
    in.startedAt = startedAt;
    in.nowMs = QDateTime::currentMSecsSinceEpoch();
    in.restartedAt = after.value(QLatin1String(KRestartedAt), 0).toLongLong();
    in.restartOption = after.value(QLatin1String(KRestartOption), true).toBool();
    const GuardDecision decision = decideGuard(in);
    if (decision.appendLine)
        appendGuardLine(log, decision.line, decision.fault);
    if (decision.restart)
    {
        after.setValue(QLatin1String(KRestartedAt), in.nowMs);
        after.sync();
        // the program and that option only: never the show (the start-up
        // decides it, and a show that crashed it while opening stays closed).
        // (w7: a test copy with its --profile)
        QProcess::startDetached(program, DtcPaths::restartArguments());
    }
    return 0;
#else
    Q_UNUSED(argc)
    Q_UNUSED(argv)
    return 0;
#endif
}

QProcessEnvironment SessionGuard::guardianEnvironment(bool scaleSetHere)
{
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    // (the size of the interface main() put from Options: the program the
    // guardian starts again takes the one saved then; one the user put in
    // his own environment stays)
    if (scaleSetHere)
        environment.remove(QStringLiteral("QT_SCALE_FACTOR"));
    return environment;
}

bool SessionGuard::startGuardian(bool scaleSetHere)
{
#if defined(Q_OS_WIN)
    State &s = state();
    if (s.mode != Active || s.guardStop != nullptr)
        return false;
    const quint64 pid = quint64(QCoreApplication::applicationPid());
    s.guardStop = CreateEventW(nullptr, TRUE, FALSE, guardEventName(pid).c_str());
    QProcess guardian;
    guardian.setProgram(QCoreApplication::applicationFilePath());
    // (w7: a test copy's guardian with its --profile)
    guardian.setArguments(DtcPaths::guardianArguments(pid));
    guardian.setProcessEnvironment(guardianEnvironment(scaleSetHere));
    const bool started = guardian.startDetached();
    if (started == false && s.guardStop != nullptr)
    {
        CloseHandle(s.guardStop);
        s.guardStop = nullptr;
    }
    if (started)
        qCInfo(lcDtc) << "guardian: on (it starts the program again after a fault)";
    return started;
#else
    Q_UNUSED(scaleSetHere)
    return false;
#endif
}

void SessionGuard::stopGuardian()
{
#if defined(Q_OS_WIN)
    State &s = state();
    if (s.guardStop == nullptr)
        return;
    SetEvent(s.guardStop);
    CloseHandle(s.guardStop);
    s.guardStop = nullptr;
#endif
}

/*********************************************************************
 * Aside
 *********************************************************************/

QString SessionGuard::dataFolder()
{
    // (w7: or a test copy's own)
    return DtcPaths::dataFolder();
}

QString SessionGuard::asideCopiesFolder()
{
    return dataFolder() + QStringLiteral("/autosave/apartadas");
}

bool SessionGuard::isRecoveryCopyFile(const QString &file)
{
    if (file.isEmpty())
        return false;
    const QFileInfo info(file);
    if (info.suffix().compare(QLatin1String("qxw"), Qt::CaseInsensitive) != 0)
        return false;
    const QString data = dataFolder();
    if (fileKey(file) == fileKey(data + QStringLiteral("/autosave.qxw")))
        return true;
    const QString parent = fileKey(info.absolutePath());
    return parent == fileKey(data + QStringLiteral("/autosave")) || parent == fileKey(asideCopiesFolder());
}

QString SessionGuard::putCopyAside(const QString &copy)
{
    const QFileInfo info(copy);
    // (w2fix: a recovery copy only: a show of the user is never moved)
    if (copy.isEmpty() || info.exists() == false || isRecoveryCopyFile(copy) == false)
        return QString();
    QDir dir(asideCopiesFolder());
    dir.mkpath(QStringLiteral("."));
    // already there (a copy put aside, opened again): it stays where it is
    if (fileKey(info.absolutePath()) == fileKey(dir.absolutePath()))
        return info.absoluteFilePath();
    const QString base = info.completeBaseName() + QLatin1Char('-') + stampNow();
    QString target = dir.filePath(base + QLatin1Char('.') + info.suffix());
    for (int i = 2; QFileInfo::exists(target) && i < 100; i++)
        target = dir.filePath(QStringLiteral("%1_%2.%3").arg(base).arg(i).arg(info.suffix()));
    if (moveFile(copy, target) == false)
        return QString();
    if (QFileInfo::exists(copy + QStringLiteral(".path")))
        moveFile(copy + QStringLiteral(".path"), target + QStringLiteral(".path"));
    // (Parte 2 · 3a: a copy of a version open keeps saying so)
    const QString version = ShowVersions::recoverySidecar(copy);
    if (QFileInfo::exists(version))
        moveFile(version, ShowVersions::recoverySidecar(target));
    return target;
}

QStringList SessionGuard::putSnapshotAside(const QString &liveFolder)
{
    QStringList moved;
    QDir dir(liveFolder + QStringLiteral("/apartadas"));
    const QString stamp = stampNow();
    for (const QString &slot : LiveSnapshot::slotFiles(liveFolder))
    {
        if (QFileInfo::exists(slot) == false)
            continue;
        dir.mkpath(QStringLiteral("."));
        // live-a.dtc -> 2026-11-21_23-41-07-a.dtc
        const QString letter = QFileInfo(slot).completeBaseName().right(1);
        const QString target = dir.filePath(stamp + QLatin1Char('-') + letter + QStringLiteral(".dtc"));
        QFile::remove(target);
        if (moveFile(slot, target))
            moved.append(target);
    }
    return moved;
}

int SessionGuard::pruneAside(const QString &folder, int maxDays, int maxKept)
{
    const QDir dir(folder);
    if (dir.exists() == false)
        return 0;
    // what goes together, and when it was put aside
    QHash<QString, QStringList> files;
    QHash<QString, QDateTime> times;
    for (const QFileInfo &file : dir.entryInfoList(QDir::Files))
    {
        const QString unit = unitOf(file.fileName());
        files[unit].append(file.absoluteFilePath());
        const QDateTime time = asideTime(file);
        if (times.contains(unit) == false || time > times.value(unit))
            times.insert(unit, time);
    }
    QStringList units = files.keys();
    std::sort(units.begin(), units.end(), [&times](const QString &a, const QString &b) {
        return times.value(a) > times.value(b);
    });
    const QDateTime oldest = QDateTime::fromMSecsSinceEpoch(now()).addDays(-maxDays);
    int removed = 0;
    for (int i = 0; i < units.count(); i++)
    {
        if (i < maxKept && times.value(units.at(i)) >= oldest)
            continue;
        for (const QString &file : files.value(units.at(i)))
            QFile::remove(file);
        removed++;
    }
    return removed;
}

QVariantList SessionGuard::asideCopies()
{
    const QDir dir(asideCopiesFolder());
    QList<QVariantMap> list;
    for (const QFileInfo &file : dir.entryInfoList({ QStringLiteral("*.qxw") }, QDir::Files))
    {
        QString show;
        QFile names(file.absoluteFilePath() + QStringLiteral(".path"));
        if (names.open(QIODevice::ReadOnly))
            show = QString::fromUtf8(names.readAll());
        QVariantMap entry;
        entry.insert(QStringLiteral("file"), file.absoluteFilePath());
        entry.insert(QStringLiteral("show"), show);
        // (the title the program gives an untitled show; Parte 2 · 3a: of a
        // version open, «EDC (versión 2026-11-20 18.40)»)
        const ShowVersions::Origin version = show.isEmpty() ? ShowVersions::readRecoverySidecar(file.absoluteFilePath())
                                                            : ShowVersions::Origin();
        entry.insert(QStringLiteral("versionOf"), version.show);
        entry.insert(QStringLiteral("title"), version.isValid() ? ShowVersions::title(version.show, version.time)
                                              : show.isEmpty() ? QCoreApplication::translate("DtcCore", "Untitled show")
                                                               : QFileInfo(show).completeBaseName());
        entry.insert(QStringLiteral("time"), file.lastModified());
        entry.insert(QStringLiteral("asideAt"), asideTime(file));
        list.append(entry);
    }
    std::sort(list.begin(), list.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return a.value(QStringLiteral("asideAt")).toDateTime() > b.value(QStringLiteral("asideAt")).toDateTime();
    });
    QVariantList result;
    for (const QVariantMap &entry : std::as_const(list))
        result.append(entry);
    return result;
}

int SessionGuard::removeAsideCopiesOf(const QString &show)
{
    if (show.isEmpty())
        return 0;
    const QString key = fileKey(show);
    int removed = 0;
    for (const QVariant &value : asideCopies())
    {
        const QVariantMap entry = value.toMap();
        const QString of = entry.value(QStringLiteral("show")).toString();
        if (of.isEmpty() || fileKey(of) != key)
            continue;
        const QString file = entry.value(QStringLiteral("file")).toString();
        QFile::remove(file);
        QFile::remove(file + QStringLiteral(".path"));
        QFile::remove(ShowVersions::recoverySidecar(file));
        removed++;
    }
    return removed;
}
