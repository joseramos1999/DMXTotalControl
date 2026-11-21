/*
  DMX Total Control
  sessionlog.cpp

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
#include <QDeadlineTimer>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QHash>
#include <QMutex>
#include <QRegularExpression>
#include <QSet>
#include <QSysInfo>
#include <QThread>
#include <QWaitCondition>
#include <atomic>

#include "sessionlog.h"
#include "qlcconfig.h"

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#else
#include <fcntl.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#endif

Q_LOGGING_CATEGORY(lcDtc, "dtc", QtInfoMsg)

namespace
{

/* the ring: slots of fixed size, a power of two of them (about 1 MB) */
constexpr int kSlots = 1024;
constexpr int kSlotBytes = 1000;
/* the rotation: sessions kept, and none older than this */
constexpr int kKeepSessions = 20;
constexpr int kKeepDays = 60;
/* a file this big: only warnings and above; then only faults */
constexpr qint64 kWarningsOnlyBytes = 20 * 1024 * 1024;
constexpr qint64 kFullBytes = 25 * 1024 * 1024;
/* the same line more than this many times in the window: summarised */
constexpr int kRepeatLimit = 20;
constexpr qint64 kRepeatWindowMs = 10000;
/* the writer looks at the ring this often */
constexpr int kWakeMs = 100;
/* the writer writes (and gives back their slots) after this many lines or
 * bytes taken from the ring */
constexpr int kBatchLines = 128;
constexpr int kBatchBytes = 12 * 1024;

/* tests: the writer stops once it took this many lines (-1: never) */
std::atomic<int> s_stallAfter { -1 };
std::atomic<bool> s_stalled { false };

/* D I W C F */
const char kLevels[] = "DIWCF";

int rankOf(QtMsgType type)
{
    switch (type)
    {
    case QtDebugMsg: return 0;
    case QtInfoMsg: return 1;
    case QtWarningMsg: return 2;
    case QtCriticalMsg: return 3;
    case QtFatalMsg: return 4;
    }
    return 2;
}

struct Slot
{
    /* Vyukov's bounded queue: pos + 1 once written, pos + kSlots once read */
    std::atomic<quint64> seq;
    /* the local date of the line, yyyymmdd (the line has only the time) */
    quint32 date;
    quint16 length;
    /* where "[category] text" starts (what makes two lines the same) */
    quint16 keyAt;
    quint8 rank;
    char line[kSlotBytes];
};

struct Ring
{
    Slot cells[kSlots];
    std::atomic<quint64> enqueue;
    std::atomic<quint64> dequeue;
    std::atomic<quint64> dropped;
};

/* (static: no heap, also for the crash filter) */
Ring s_ring;

struct Repeat
{
    qint64 since = 0;
    int count = 0;
    int dropped = 0;
    quint8 rank = 1;
};

struct State
{
    std::atomic<bool> installed { false };
    std::atomic<bool> paused { false };
    QtMessageHandler previous = nullptr;
    QString fileName;
    bool debug = false;
    quint64 guiThread = 0;
    qint64 warningsOnly = kWarningsOnlyBytes;
    qint64 full = kFullBytes;

    QThread *writer = nullptr;
    QMutex mutex;
    QWaitCondition wake;
    QWaitCondition drained;
    /* under the mutex */
    bool stopping = false;
    quint64 written = 0;

    /* the writer's own */
    QElapsedTimer clock;
    qint64 bytes = 0;
    quint32 lastDate = 0;
    bool warningsOnlyTold = false;
    bool fullTold = false;
    quint64 droppedTold = 0;
    QHash<QByteArray, Repeat> repeats;
};

State s_state;

/*********************************************************************
 * The file (native: unbuffered, also from the thread at fault)
 *********************************************************************/

#if defined(Q_OS_WIN)
HANDLE s_file = INVALID_HANDLE_VALUE;

bool openFile(const QString &path)
{
    s_file = CreateFileW(reinterpret_cast<const wchar_t *>(QDir::toNativeSeparators(path).utf16()),
                         FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    return s_file != INVALID_HANDLE_VALUE;
}

bool fileOpen()
{
    return s_file != INVALID_HANDLE_VALUE;
}

bool writeRaw(const char *data, qint64 length)
{
    while (length > 0 && s_file != INVALID_HANDLE_VALUE)
    {
        DWORD done = 0;
        if (WriteFile(s_file, data, DWORD(qMin<qint64>(length, 1 << 20)), &done, nullptr) == FALSE || done == 0)
            return false;
        data += done;
        length -= done;
    }
    return length == 0;
}

void syncFile()
{
    if (s_file != INVALID_HANDLE_VALUE)
        FlushFileBuffers(s_file);
}

void closeFile()
{
    if (s_file != INVALID_HANDLE_VALUE)
        CloseHandle(s_file);
    s_file = INVALID_HANDLE_VALUE;
}

quint64 threadTag()
{
    return quint64(GetCurrentThreadId());
}
#else
int s_file = -1;

bool openFile(const QString &path)
{
    s_file = ::open(QFile::encodeName(path).constData(), O_WRONLY | O_CREAT | O_APPEND, 0644);
    return s_file >= 0;
}

bool fileOpen()
{
    return s_file >= 0;
}

bool writeRaw(const char *data, qint64 length)
{
    while (length > 0 && s_file >= 0)
    {
        const ssize_t done = ::write(s_file, data, size_t(length));
        if (done <= 0)
            return false;
        data += done;
        length -= done;
    }
    return length == 0;
}

void syncFile()
{
    if (s_file >= 0)
        ::fsync(s_file);
}

void closeFile()
{
    if (s_file >= 0)
        ::close(s_file);
    s_file = -1;
}

quint64 threadTag()
{
    return quint64(quintptr(QThread::currentThreadId()));
}
#endif

/*********************************************************************
 * A line: "23:41:07.512 W G [category] text", into a buffer (no heap)
 *********************************************************************/

char *putDigits(char *p, int value, int width)
{
    for (int i = width - 1; i >= 0; i--)
    {
        p[i] = char('0' + value % 10);
        value /= 10;
    }
    return p + width;
}

char *putText(char *p, const char *end, const char *text, int max = 1 << 30)
{
    for (int i = 0; text[i] != 0 && i < max && p < end; i++)
        *p++ = text[i];
    return p;
}

char *putNumber(char *p, const char *end, quint64 value)
{
    char digits[24];
    int n = 0;
    do
    {
        digits[n++] = char('0' + value % 10);
        value /= 10;
    } while (value != 0 && n < 24);
    while (n > 0 && p < end)
        *p++ = digits[--n];
    return p;
}

/* $text in UTF-8; a line break starts an indented line, other control
 * characters are spaces. False when it was cut short */
bool putUtf8(char *&p, const char *end, const QString &text)
{
    const QChar *u = text.constData();
    const qsizetype n = text.size();
    for (qsizetype i = 0; i < n; i++)
    {
        char32_t c = u[i].unicode();
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && u[i + 1].unicode() >= 0xDC00 && u[i + 1].unicode() < 0xE000)
        {
            c = 0x10000 + ((c - 0xD800) << 10) + (u[i + 1].unicode() - 0xDC00);
            i++;
        }
        else if (c >= 0xD800 && c < 0xE000)
        {
            c = 0xFFFD;
        }
        if (c == '\r')
            continue;
        if (c == '\n')
        {
            if (end - p < 6)
                return false;
            p = putText(p, end, "\r\n    ");
            continue;
        }
        if (c < 0x20)
            c = ' ';
        const int need = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
        if (end - p < need)
            return false;
        if (need == 1)
        {
            *p++ = char(c);
        }
        else if (need == 2)
        {
            *p++ = char(0xC0 | (c >> 6));
            *p++ = char(0x80 | (c & 0x3F));
        }
        else if (need == 3)
        {
            *p++ = char(0xE0 | (c >> 12));
            *p++ = char(0x80 | ((c >> 6) & 0x3F));
            *p++ = char(0x80 | (c & 0x3F));
        }
        else
        {
            *p++ = char(0xF0 | (c >> 18));
            *p++ = char(0x80 | ((c >> 12) & 0x3F));
            *p++ = char(0x80 | ((c >> 6) & 0x3F));
            *p++ = char(0x80 | (c & 0x3F));
        }
    }
    return true;
}

/* the line into $out (at most $capacity bytes, without its end), its date
 * in $date and where its "[category]" starts in $keyAt: its length */
int formatLine(char *out, int capacity, int rank, const char *category, const QString &message,
               quint32 *date, int *keyAt)
{
    int year, month, day, hour, minute, second, msec;
#if defined(Q_OS_WIN)
    SYSTEMTIME now;
    GetLocalTime(&now);
    year = now.wYear; month = now.wMonth; day = now.wDay;
    hour = now.wHour; minute = now.wMinute; second = now.wSecond; msec = now.wMilliseconds;
#else
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    struct tm local;
    localtime_r(&tv.tv_sec, &local);
    year = local.tm_year + 1900; month = local.tm_mon + 1; day = local.tm_mday;
    hour = local.tm_hour; minute = local.tm_min; second = local.tm_sec; msec = int(tv.tv_usec / 1000);
#endif
    *date = quint32(year * 10000 + month * 100 + day);

    // (room for "…" when the text is cut)
    const char *end = out + capacity - 3;
    char *p = out;
    p = putDigits(p, hour, 2);
    *p++ = ':';
    p = putDigits(p, minute, 2);
    *p++ = ':';
    p = putDigits(p, second, 2);
    *p++ = '.';
    p = putDigits(p, msec, 3);
    *p++ = ' ';
    *p++ = kLevels[qBound(0, rank, 4)];
    *p++ = ' ';
    const quint64 thread = threadTag();
    if (thread == s_state.guiThread)
        *p++ = 'G';
    else
        p = putNumber(p, end, thread);
    *p++ = ' ';
    *keyAt = int(p - out);
    *p++ = '[';
    p = putText(p, end, category != nullptr && category[0] != 0 ? category : "default", 40);
    *p++ = ']';
    *p++ = ' ';
    if (putUtf8(p, end, message) == false)
        p = putText(p, out + capacity, "\xE2\x80\xA6");
    return int(p - out);
}

/* the same, for the lines of the log itself (category "log") */
QByteArray ownLine(int rank, const QString &text)
{
    char buffer[kSlotBytes];
    quint32 date = 0;
    int keyAt = 0;
    const int length = formatLine(buffer, kSlotBytes, rank, "log", text, &date, &keyAt);
    return QByteArray(buffer, length) + "\r\n";
}

/*********************************************************************
 * Who logs: into the ring, never waiting
 *********************************************************************/

void push(int rank, const char *category, const QString &message)
{
    quint64 pos = s_ring.enqueue.load(std::memory_order_relaxed);
    Slot *slot = nullptr;
    for (;;)
    {
        slot = &s_ring.cells[pos & (kSlots - 1)];
        const quint64 seq = slot->seq.load(std::memory_order_acquire);
        const qint64 diff = qint64(seq - pos);
        if (diff == 0)
        {
            if (s_ring.enqueue.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed))
                break;
        }
        else if (diff < 0)
        {
            // full: the writer can't keep up (it says how many were lost)
            s_ring.dropped.fetch_add(1, std::memory_order_relaxed);
            return;
        }
        else
        {
            pos = s_ring.enqueue.load(std::memory_order_relaxed);
        }
    }
    quint32 date = 0;
    int keyAt = 0;
    slot->length = quint16(formatLine(slot->line, kSlotBytes, rank, category, message, &date, &keyAt));
    slot->date = date;
    slot->keyAt = quint16(keyAt);
    slot->rank = quint8(rank);
    slot->seq.store(pos + 1, std::memory_order_release);
}

void handler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    // (a message raised while one is logged goes on to the handler before)
    thread_local bool inside = false;
    if (inside == false && s_state.installed.load(std::memory_order_acquire))
    {
        inside = true;
        const int rank = rankOf(type);
        if (type == QtFatalMsg)
        {
            // the program ends right after it: written at once
            char buffer[kSlotBytes];
            quint32 date = 0;
            int keyAt = 0;
            const int length = formatLine(buffer, kSlotBytes, rank, context.category, message, &date, &keyAt);
            SessionLog::writeNow(buffer, length);
        }
        else if (rank > 0 || s_state.debug)
        {
            push(rank, context.category, message);
        }
        inside = false;
    }
    if (s_state.previous != nullptr)
        s_state.previous(type, context, message);
}

/*********************************************************************
 * The writer («dtc-log»)
 *********************************************************************/

QString sizeText(qint64 bytes)
{
    return bytes >= 1024 * 1024 ? QStringLiteral("%1 MB").arg(bytes / (1024 * 1024))
                                : QStringLiteral("%1 bytes").arg(bytes);
}

/* $text (one line, without its end) unless the size of the file says no */
void appendLimited(State &st, QByteArray &out, const QByteArray &text, int rank)
{
    if (st.bytes >= st.full && rank < 4)
        return;
    if (st.bytes >= st.warningsOnly && rank < 2)
        return;
    out += text;
    out += "\r\n";
    st.bytes += text.size() + 2;
    if (st.warningsOnlyTold == false && st.bytes >= st.warningsOnly)
    {
        st.warningsOnlyTold = true;
        const QByteArray told = ownLine(2, QStringLiteral("the log is %1: from here only warnings and above")
                                              .arg(sizeText(st.warningsOnly)));
        out += told;
        st.bytes += told.size();
    }
    if (st.fullTold == false && st.bytes >= st.full)
    {
        st.fullTold = true;
        const QByteArray told = ownLine(2, QStringLiteral("log full (%1): from here only faults")
                                              .arg(sizeText(st.full)));
        out += told;
        st.bytes += told.size();
    }
}

/* "repeated N more times": the repeats whose window is over (all at the end) */
void summariseRepeats(State &st, QByteArray &out, bool all)
{
    const qint64 now = st.clock.elapsed();
    for (auto it = st.repeats.begin(); it != st.repeats.end();)
    {
        if (all == false && now - it->since < kRepeatWindowMs)
        {
            ++it;
            continue;
        }
        if (it->dropped > 0)
        {
            const QByteArray text = ownLine(it->rank, QStringLiteral("repeated %1 more times in %2 s: %3")
                                                          .arg(it->dropped).arg(kRepeatWindowMs / 1000)
                                                          .arg(QString::fromUtf8(it.key().mid(1))));
            appendLimited(st, out, text.chopped(2), it->rank);
        }
        it = st.repeats.erase(it);
    }
}

void process(State &st, QByteArray &out, const QByteArray &text, int rank, quint32 date, int keyAt)
{
    // the date when it changes (the lines have only the time; two threads
    // around midnight never make it go back)
    if (date > st.lastDate)
    {
        if (st.lastDate != 0)
        {
            const QString day = QStringLiteral("%1-%2-%3").arg(date / 10000, 4, 10, QLatin1Char('0'))
                                    .arg((date / 100) % 100, 2, 10, QLatin1Char('0'))
                                    .arg(date % 100, 2, 10, QLatin1Char('0'));
            const QByteArray line = ownLine(1, QStringLiteral("date ") + day);
            out += line;
            st.bytes += line.size();
        }
        st.lastDate = date;
    }

    // the same line again and again (an interface that fails each frame)
    const QByteArray key = QByteArray(1, kLevels[rank]) + text.mid(keyAt);
    const qint64 now = st.clock.elapsed();
    auto it = st.repeats.find(key);
    if (it != st.repeats.end() && now - it->since >= kRepeatWindowMs)
    {
        if (it->dropped > 0)
        {
            const QByteArray summary = ownLine(rank, QStringLiteral("repeated %1 more times in %2 s: %3")
                                                         .arg(it->dropped).arg(kRepeatWindowMs / 1000)
                                                         .arg(QString::fromUtf8(key.mid(1))));
            appendLimited(st, out, summary.chopped(2), rank);
        }
        st.repeats.erase(it);
        it = st.repeats.end();
    }
    if (it == st.repeats.end())
    {
        // (many different lines: the old windows go)
        if (st.repeats.size() >= 2000)
            summariseRepeats(st, out, true);
        Repeat repeat;
        repeat.since = now;
        repeat.rank = quint8(rank);
        it = st.repeats.insert(key, repeat);
    }
    if (++it->count > kRepeatLimit)
    {
        it->dropped++;
        return;
    }
    appendLimited(st, out, text, rank);
}

void drain(State &st)
{
    // the slots read stay in the ring until their lines are in the file: a
    // fault meanwhile (writeNow() starts at dequeue) writes them itself
    // rather than lose them (a few lines may then be written twice). Small
    // batches: a held slot is a slot who logs can't use
    QByteArray out;
    quint64 first = s_ring.dequeue.load(std::memory_order_relaxed);
    quint64 pos = first;
    auto release = [&first](quint64 upTo) {
        for (quint64 p = first; p < upTo; p++)
            s_ring.cells[p & (kSlots - 1)].seq.store(p + kSlots, std::memory_order_release);
        s_ring.dequeue.store(upTo, std::memory_order_release);
        first = upTo;
    };
    for (;;)
    {
        Slot &slot = s_ring.cells[pos & (kSlots - 1)];
        // (empty, or a line still being written: the next time; a whole
        // ring held: its first slot is still this batch's)
        if (slot.seq.load(std::memory_order_acquire) != pos + 1)
            break;
        const QByteArray text(slot.line, slot.length);
        const int rank = slot.rank;
        const quint32 date = slot.date;
        const int keyAt = slot.keyAt;
        pos++;
        process(st, out, text, rank, date, keyAt);
        // (tests: the writer stops here, its lines taken and not written)
        if (s_stallAfter.load() >= 0 && pos - first >= quint64(s_stallAfter.load()))
        {
            s_stalled = true;
            while (s_stallAfter.load() >= 0)
                QThread::msleep(5);
            s_stalled = false;
        }
        if (out.size() > kBatchBytes || pos - first >= quint64(kBatchLines))
        {
            writeRaw(out.constData(), out.size());
            out.clear();
            release(pos);
        }
    }
    // the lines lost while the ring was full
    const quint64 dropped = s_ring.dropped.load(std::memory_order_relaxed);
    if (dropped > st.droppedTold)
    {
        const QByteArray line = ownLine(2, QStringLiteral("%1 lines lost: the log could not keep up")
                                               .arg(dropped - st.droppedTold));
        appendLimited(st, out, line.chopped(2), 2);
        st.droppedTold = dropped;
    }
    summariseRepeats(st, out, false);
    if (out.isEmpty() == false)
        writeRaw(out.constData(), out.size());
    release(pos);
}

void writerLoop()
{
    State &st = s_state;
    for (;;)
    {
        const quint64 upTo = s_ring.dequeue.load(std::memory_order_acquire);
        if (st.paused.load() == false)
            drain(st);
        QMutexLocker locker(&st.mutex);
        st.written = st.paused.load() ? upTo : s_ring.dequeue.load(std::memory_order_acquire);
        st.drained.wakeAll();
        if (st.stopping)
            break;
        st.wake.wait(&st.mutex, kWakeMs);
    }
    // what came last, and every repeat still counted
    QByteArray out;
    drain(st);
    summariseRepeats(st, out, true);
    if (out.isEmpty() == false)
        writeRaw(out.constData(), out.size());
}

#if defined(Q_OS_WIN)
double totalMemoryGb()
{
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status) == FALSE)
        return 0;
    return double(status.ullTotalPhys) / (1024.0 * 1024.0 * 1024.0);
}
#else
double totalMemoryGb()
{
    const long pages = sysconf(_SC_PHYS_PAGES);
    const long size = sysconf(_SC_PAGE_SIZE);
    return pages > 0 && size > 0 ? double(pages) * double(size) / (1024.0 * 1024.0 * 1024.0) : 0;
}
#endif

/* the lines that tell how a session ended */
bool isFaultText(const QString &text)
{
    return text.startsWith(QLatin1String("FAULT")) || text.startsWith(QLatin1String("ABORT")) ||
           text.startsWith(QLatin1String("TERMINATE"));
}

} // namespace

/*********************************************************************
 * SessionLog
 *********************************************************************/

bool SessionLog::install(const QString &folder, const QStringList &keep)
{
    State &st = s_state;
    if (st.installed.load())
        return true;

    QDir dir(folder);
    if (dir.mkpath(QStringLiteral(".")) == false)
        return false;
    const QDateTime now = QDateTime::currentDateTime();
    // the newest one is the session before this one (only the program that
    // holds the lock writes a log): never deleted, however old it is (a
    // laptop left two months after a fault, its end still to be told)
    QStringList kept = keep;
    const QStringList sessions = dir.entryList({ QStringLiteral("session-*.txt") }, QDir::Files,
                                               QDir::Name | QDir::Reversed);
    if (sessions.isEmpty() == false)
        kept.append(dir.absoluteFilePath(sessions.first()));
    // (room for this one among the newest)
    rotate(dir.absolutePath(), kKeepSessions - 1, kKeepDays, kept, now);

    const QString base = QStringLiteral("session-") + now.toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss"));
    QString path = dir.absoluteFilePath(base + QStringLiteral(".txt"));
    // (two starts in one second: "_2" sorts after it)
    for (int i = 2; QFileInfo::exists(path) && i < 100; i++)
        path = dir.absoluteFilePath(QStringLiteral("%1_%2.txt").arg(base).arg(i));
    if (openFile(path) == false)
        return false;

    // an empty ring (a test installs it again)
    for (int i = 0; i < kSlots; i++)
        s_ring.cells[i].seq.store(quint64(i), std::memory_order_relaxed);
    s_ring.enqueue.store(0);
    s_ring.dequeue.store(0);
    s_ring.dropped.store(0);

    st.fileName = path;
    st.debug = qEnvironmentVariableIntValue("DTC_LOG_DEBUG") == 1;
    st.guiThread = threadTag();
    st.paused = false;
    st.stopping = false;
    st.written = 0;
    st.clock.start();
    st.bytes = 0;
    st.lastDate = 0;
    st.warningsOnlyTold = false;
    st.fullTold = false;
    st.droppedTold = 0;
    st.repeats.clear();

    // its first lines, before anything else can come
    QByteArray header;
    for (const QString &line : systemLines())
        header += ownLine(1, line);
    writeRaw(header.constData(), header.size());
    st.bytes = header.size();
    st.lastDate = quint32(now.date().year() * 10000 + now.date().month() * 100 + now.date().day());

    st.writer = QThread::create(writerLoop);
    st.writer->setObjectName(QStringLiteral("dtc-log"));
    st.writer->start();

    st.installed.store(true, std::memory_order_release);
    st.previous = qInstallMessageHandler(handler);
    return true;
}

bool SessionLog::installed()
{
    return s_state.installed.load();
}

QString SessionLog::fileName()
{
    return s_state.installed.load() ? s_state.fileName : QString();
}

bool SessionLog::flush(int timeoutMs)
{
    State &st = s_state;
    if (st.installed.load() == false)
        return false;
    const quint64 target = s_ring.enqueue.load(std::memory_order_acquire);
    const QDeadlineTimer deadline(timeoutMs);
    QMutexLocker locker(&st.mutex);
    while (st.written < target)
    {
        st.wake.wakeAll();
        if (st.drained.wait(&st.mutex, deadline) == false)
            return false;
    }
    return true;
}

void SessionLog::end(int exitCode)
{
    State &st = s_state;
    if (st.installed.load() == false)
        return;
    // nothing more comes in; what came is written
    qInstallMessageHandler(st.previous);
    st.installed.store(false);
    st.paused = false;
    {
        QMutexLocker locker(&st.mutex);
        st.stopping = true;
        st.wake.wakeAll();
    }
    st.writer->wait();
    delete st.writer;
    st.writer = nullptr;

    const QByteArray last = ownLine(1, QStringLiteral("clean exit (code %1)").arg(exitCode));
    writeRaw(last.constData(), last.size());
    closeFile();
    st.fileName.clear();
}

void SessionLog::writeNow(const char *text, int length)
{
    if (fileOpen() == false)
        return;
    // what the writer hasn't written yet, oldest first (a line still being
    // written is left out)
    const quint64 from = s_ring.dequeue.load(std::memory_order_acquire);
    const quint64 to = s_ring.enqueue.load(std::memory_order_acquire);
    for (quint64 pos = from; pos < to && pos - from < quint64(kSlots); pos++)
    {
        const Slot &slot = s_ring.cells[pos & (kSlots - 1)];
        if (slot.seq.load(std::memory_order_acquire) != pos + 1)
            continue;
        writeRaw(slot.line, slot.length);
        writeRaw("\r\n", 2);
    }
    if (text != nullptr && length > 0)
    {
        writeRaw(text, length);
        writeRaw("\r\n", 2);
    }
    syncFile();
}

quint64 SessionLog::droppedLines()
{
    return s_ring.dropped.load();
}

void SessionLog::rotate(const QString &folder, int keepCount, int maxDays,
                        const QStringList &keep, const QDateTime &now)
{
    QSet<QString> kept;
    for (const QString &file : keep)
        if (file.isEmpty() == false)
            kept.insert(QFileInfo(file).fileName().toCaseFolded());

    // the newest first: the names are the times they started
    const QDir dir(folder);
    const QFileInfoList files = dir.entryInfoList({ QStringLiteral("session-*.txt") }, QDir::Files,
                                                  QDir::Name | QDir::Reversed);
    int count = 0;
    for (const QFileInfo &file : files)
    {
        if (kept.contains(file.fileName().toCaseFolded()))
            continue;
        const bool old = file.lastModified().msecsTo(now) > qint64(maxDays) * 24 * 3600 * 1000;
        if (old || count >= keepCount)
            QFile::remove(file.absoluteFilePath());
        else
            count++;
    }
}

QStringList SessionLog::systemLines()
{
    QStringList lines;
    lines << QStringLiteral("%1 %2: session log, started %3")
             .arg(QStringLiteral(APPNAME), QStringLiteral(APPVERSION),
                  QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    lines << QStringLiteral("program %1 (%2), Qt %3 (built with %4), process %5")
             .arg(QStringLiteral(APPVERSION), QSysInfo::buildCpuArchitecture(), QString::fromLatin1(qVersion()),
                  QStringLiteral(QT_VERSION_STR))
             .arg(QCoreApplication::applicationPid());
    lines << QStringLiteral("system %1 (kernel %2), %3, %4 processors, %5 GB of memory")
             .arg(QSysInfo::prettyProductName(), QSysInfo::kernelVersion(), QSysInfo::currentCpuArchitecture())
             .arg(QThread::idealThreadCount())
             .arg(totalMemoryGb(), 0, 'f', 1);
    lines << QStringLiteral("lines: info and above%1")
             .arg(qEnvironmentVariableIntValue("DTC_LOG_DEBUG") == 1 ? QStringLiteral(", debug too (DTC_LOG_DEBUG=1)")
                                                                     : QString());
    return lines;
}

QStringList SessionLog::lastLines(const QString &path, int count)
{
    QFile file(path);
    if (count <= 0 || file.open(QIODevice::ReadOnly) == false)
        return QStringList();

    // from the end, until there are enough lines (at most 16 MB of it)
    qint64 from = file.size();
    QByteArray tail;
    while (from > 0 && tail.count('\n') <= count && tail.size() < 16 * 1024 * 1024)
    {
        const qint64 chunk = qMin<qint64>(65536, from);
        from -= chunk;
        if (file.seek(from) == false)
            break;
        tail.prepend(file.read(chunk));
    }
    QStringList lines = QString::fromUtf8(tail).split(QLatin1Char('\n'));
    for (QString &line : lines)
        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
    if (lines.isEmpty() == false && lines.last().isEmpty())
        lines.removeLast();
    // (the first one read may be the end of a line)
    if (from > 0 && lines.isEmpty() == false)
        lines.removeFirst();
    return lines.mid(qMax(0, int(lines.size()) - count));
}

SessionLog::End SessionLog::classifyEnd(const QStringList &lines, const QString &endedBy, const QDate &started)
{
    static const QRegularExpression timed(QStringLiteral("^(\\d\\d):(\\d\\d):(\\d\\d)\\.(\\d\\d\\d) \\S \\S+ \\[([^\\]]*)\\] (.*)$"));
    End end;
    bool clean = false;
    QDate date = started;
    QTime last;
    for (const QString &line : lines)
    {
        const QRegularExpressionMatch match = timed.match(line);
        if (match.hasMatch() == false)
        {
            // (a line written at a fault without the usual start)
            if (isFaultText(line.trimmed()))
            {
                end.kind = EndFault;
                end.line = line.trimmed();
            }
            continue;
        }
        const QTime time(match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt(),
                         match.captured(4).toInt());
        const QString category = match.captured(5);
        const QString text = match.captured(6);
        // past midnight (the log says the date too: "date 2026-11-22")
        if (date.isValid() && last.isValid() && time.msecsTo(last) > 12 * 3600 * 1000)
            date = date.addDays(1);
        if (category == QLatin1String("log") && text.startsWith(QLatin1String("date ")))
        {
            const QDate day = QDate::fromString(text.mid(5, 10), QStringLiteral("yyyy-MM-dd"));
            if (day.isValid())
                date = day;
        }
        last = time;
        if (isFaultText(text))
        {
            end.kind = EndFault;
            end.line = line;
        }
        else if (category == QLatin1String("log") && text.startsWith(QLatin1String("clean exit")))
        {
            clean = true;
        }
    }
    if (end.kind != EndFault)
        end.kind = clean ? EndClean : endedBy == QLatin1String("windows") ? EndWindows : EndSilent;
    if (date.isValid() && last.isValid())
        end.lastAt = QDateTime(date, last);
    return end;
}

SessionLog::End SessionLog::classifyFile(const QString &file, const QString &endedBy)
{
    // session-yyyy-MM-dd_HH-mm-ss.txt
    const QDate started = QDate::fromString(QFileInfo(file).fileName().mid(8, 10), QStringLiteral("yyyy-MM-dd"));
    return classifyEnd(lastLines(file, 200), endedBy, started);
}

void SessionLog::setLimitsForTest(qint64 warningsOnlyBytes, qint64 fullBytes)
{
    s_state.warningsOnly = warningsOnlyBytes > 0 ? warningsOnlyBytes : kWarningsOnlyBytes;
    s_state.full = fullBytes > 0 ? fullBytes : kFullBytes;
}

void SessionLog::setWriterPausedForTest(bool paused)
{
    s_state.paused = paused;
    QMutexLocker locker(&s_state.mutex);
    s_state.wake.wakeAll();
}

void SessionLog::setWriterStallForTest(int afterLines)
{
    s_stallAfter = afterLines;
}

bool SessionLog::writerStalledForTest()
{
    return s_stalled.load();
}
