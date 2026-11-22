/*
  DMX Total Control
  showversions.cpp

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
#include <QDesktopServices>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QPointer>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>
#include <QMutex>
#include <QFile>
#include <QDir>
#include <QSet>
#include <QUrl>
#include <QXmlStreamReader>
#include <algorithm>
#include <atomic>
#include <cstring>

#include "showversions.h"
#include "updatechecker.h"
#include "sessionlog.h"
#include "qlcconfig.h"

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#endif

namespace
{

/* The hooks, read by the workers too (copied under the lock). (w3fix) Never
 * destroyed: a worker left running at the end (a folder that doesn't
 * answer) never touches an object gone */
QMutex &hookMutex()
{
    static QMutex *mutex = new QMutex;
    return *mutex;
}
std::function<bool(const QString &)> &discardHook()
{
    static auto *hook = new std::function<bool(const QString &)>;
    return *hook;
}
std::function<bool(const QString &)> &openFolderHook()
{
    static auto *hook = new std::function<bool(const QString &)>;
    return *hook;
}
std::function<QDateTime()> &clockHook()
{
    static auto *hook = new std::function<QDateTime()>;
    return *hook;
}
std::function<bool(const QString &)> &placeholderHook()
{
    static auto *hook = new std::function<bool(const QString &)>;
    return *hook;
}
/* (w3fix) The copies of large shows that a version waiting for the worker
 * still needs (fileKey): the others of their folder are leftovers */
QSet<QString> &pendingCopies()
{
    static auto *copies = new QSet<QString>;
    return *copies;
}
template <typename T> T hook(T &(*which)())
{
    QMutexLocker locker(&hookMutex());
    return which();
}

std::atomic<int> s_listingDelay { 0 };
std::atomic<int> s_recycleBinCalls { 0 };
std::atomic<int> s_creatorReads { 0 };
std::atomic<int> s_listings { 0 };
// (w3fix)
std::atomic<qint64> s_largeShow { ShowVersions::kLargeShow };
std::atomic<int> s_endWait { 5000 };
std::atomic<quint64> s_copySerial { 0 };

/* The time in the name of a version */
QString stampFormat()
{
    return QStringLiteral("yyyy-MM-dd HH.mm.ss");
}

/* What follows the name of the show in the name of a version */
QString stampPattern()
{
    return QStringLiteral(" (\\d{4}-\\d{2}-\\d{2} \\d{2}\\.\\d{2}\\.\\d{2})(?: \\((\\d+)\\))?\\.qxw$");
}

QRegularExpression namePattern(const QString &showName)
{
    return QRegularExpression(QLatin1Char('^') + QRegularExpression::escape(showName) + stampPattern(),
                              QRegularExpression::CaseInsensitiveOption);
}

bool matchName(const QRegularExpression &pattern, const QString &fileName, QDateTime *time, int *suffix,
               QString *showName = nullptr)
{
    const QRegularExpressionMatch match = pattern.match(fileName);
    if (match.hasMatch() == false)
        return false;
    // (the captures after the name of the show: one more with "(.+)")
    const int first = showName != nullptr ? 2 : 1;
    const QDateTime stamp = QDateTime::fromString(match.captured(first), stampFormat());
    if (stamp.isValid() == false)
        return false;
    if (time != nullptr)
        *time = stamp;
    if (suffix != nullptr)
        *suffix = match.captured(first + 1).toInt();
    if (showName != nullptr)
        *showName = match.captured(1);
    return true;
}

/* A file as one key, however its path is written */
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

/* The text of a file error: its number and the system's text */
QString fileErrorText(const QFileDevice &file, const char *what)
{
    return QStringLiteral("%1, file error %2: %3").arg(QLatin1String(what)).arg(int(file.error())).arg(file.errorString());
}

/* $file pruned: the hook, else the Recycle Bin where there is one, else deleted */
bool discard(const QString &file, bool *toRecycleBin)
{
    const std::function<bool(const QString &)> discardFile = hook(discardHook);
    if (discardFile)
        return discardFile(file);
    // (never from the tests, whatever they forgot: their files are deleted)
    if (QStandardPaths::isTestModeEnabled() == false)
    {
        s_recycleBinCalls++;
        if (QFile::moveToTrash(file))
        {
            if (toRecycleBin != nullptr)
                *toRecycleBin = true;
            return true;
        }
    }
    return QFile::remove(file);
}

/* A file whose content is not on this computer: the cloud has it */
bool isPlaceholder(const QString &file)
{
    const std::function<bool(const QString &)> placeholder = hook(placeholderHook);
    if (placeholder)
        return placeholder(file);
#if defined(Q_OS_WIN)
    const QString native = QDir::toNativeSeparators(file);
    const DWORD attributes = GetFileAttributesW(reinterpret_cast<const wchar_t *>(native.utf16()));
    if (attributes == INVALID_FILE_ATTRIBUTES)
        return false;
    // FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS, FILE_ATTRIBUTE_RECALL_ON_OPEN
    // (not in every SDK), FILE_ATTRIBUTE_OFFLINE
    const DWORD recall = 0x00400000 | 0x00040000 | FILE_ATTRIBUTE_OFFLINE;
    return (attributes & recall) != 0;
#else
    return false;
#endif
}

/* « · 1.1.0»: the version of DMX Total Control that saved it, when it is
 * another one than this program */
QString savedWithText(const ShowVersions::Creator &creator)
{
    if (creator.name != QLatin1String(APPNAME) || creator.version.isEmpty())
        return QString();
    if (UpdateChecker::compareVersions(creator.version, QStringLiteral(APPVERSION)) == 0)
        return QString();
    QString version = creator.version.trimmed();
    if (version.endsWith(QLatin1String(" GIT"), Qt::CaseInsensitive))
        version.chop(4);
    return version.trimmed();
}

/* (w3fix) The copy of a large show for its version: a name of its own for
 * each Save («.EDC.<pid>-<n>.dtcversion»), known while its version waits */
QString newCopyName(const QString &folder, const QString &base)
{
    const QString serial = QString::number(QCoreApplication::applicationPid()) + QLatin1Char('-') +
                           QString::number(++s_copySerial);
    return QDir(folder).filePath(QLatin1Char('.') + base + QLatin1Char('.') + serial + QStringLiteral(".dtcversion"));
}

void forgetCopy(const QString &copy)
{
    QMutexLocker locker(&hookMutex());
    pendingCopies().remove(fileKey(copy));
}

/* The copies of $base in $folder no version waits for (a session that
 * closed meanwhile left them): they go. Never one a version waits for */
void removeLeftoverCopies(const QString &folder, const QString &base)
{
    const QString prefix = QLatin1Char('.') + base + QLatin1Char('.');
    const QDir dir(folder);
    for (const QString &name : dir.entryList({ QStringLiteral("*.dtcversion") }, QDir::Files | QDir::Hidden))
    {
        if (name.startsWith(prefix, Qt::CaseInsensitive) == false)
            continue;
        const QString file = dir.filePath(name);
        bool pending;
        {
            QMutexLocker locker(&hookMutex());
            pending = pendingCopies().contains(fileKey(file));
        }
        if (pending == false)
            QFile::remove(file);
    }
    // (the one name of before w3fix)
    QFile::remove(dir.filePath(QLatin1Char('.') + base + QStringLiteral(".dtcversion")));
}

/* $file holds exactly $bytes (read in pieces: a large show) */
bool sameContent(const QString &file, const QByteArray &bytes)
{
    QFile in(file);
    if (in.open(QIODevice::ReadOnly) == false || in.size() != bytes.size())
        return false;
    qint64 at = 0;
    while (at < bytes.size())
    {
        const QByteArray piece = in.read(1024 * 1024);
        if (piece.isEmpty() || at + piece.size() > bytes.size() ||
            std::memcmp(bytes.constData() + at, piece.constData(), size_t(piece.size())) != 0)
            return false;
        at += piece.size();
    }
    return true;
}

} // namespace

/* (w3fix) The writes handed over, by the worker's own account: [id, show] */
struct ShowVersions::PendingWrites
{
    QMutex mutex;
    QList<QPair<quint64, QString>> jobs;
};

ShowVersions::ShowVersions(QObject *parent)
    : QObject(parent)
    , m_pendingWrites(std::make_shared<PendingWrites>())
    , m_listPool(new QThreadPool)
    , m_writePool(new QThreadPool)
{
    // one listing at a time, the writes one after the other
    m_listPool->setMaxThreadCount(1);
    m_writePool->setMaxThreadCount(1);
}

ShowVersions::~ShowVersions()
{
    // the versions handed over are written before the program goes (a few
    // ms each). A folder that doesn't answer: left after a while (the pool
    // with it: deleting it would wait for ever)
    if (m_writePool->waitForDone(s_endWait))
    {
        delete m_writePool;
    }
    else
    {
        // (w3fix) which ones, by the worker's own account: the first is the
        // one it writes, the folder of that show didn't answer; the others
        // wait behind it. Never told on the screen: the window is gone
        QList<QPair<quint64, QString>> jobs;
        {
            QMutexLocker locker(&m_pendingWrites->mutex);
            jobs = m_pendingWrites->jobs;
        }
        const QString stuck = jobs.isEmpty() ? QString() : QFileInfo(jobs.first().second).absoluteFilePath();
        for (int i = 0; i < jobs.count(); i++)
            qCWarning(lcDtc).noquote() << "version not written at the end:" << QFileInfo(jobs.at(i).second).absoluteFilePath()
                                       << (i == 0 ? QStringLiteral("(its versions folder didn't answer)")
                                                  : "(waiting behind the version of " + stuck + ")");
        if (jobs.isEmpty())
            qCWarning(lcDtc) << "a version was still being written at the end";
    }
    if (m_listPool->waitForDone(2000))
        delete m_listPool;
}

/*********************************************************************
 * Names and folders
 *********************************************************************/

QStringList ShowVersions::folderNames()
{
    return { QStringLiteral("Versiones"), QStringLiteral("Versions"), QStringLiteral("Versões"),
             QStringLiteral("Versioni"), QStringLiteral("Versionen") };
}

QString ShowVersions::folderNameFor(const QString &language)
{
    const QString code = (language.isNull() ? QLocale().name() : language).left(2).toLower();
    const QStringList names = folderNames();
    if (code == QLatin1String("es"))
        return names.at(0);
    if (code == QLatin1String("pt"))
        return names.at(2);
    if (code == QLatin1String("it"))
        return names.at(3);
    if (code == QLatin1String("de"))
        return names.at(4);
    // (English, French and the rest)
    return names.at(1);
}

bool ShowVersions::isFolderName(const QString &name)
{
    for (const QString &known : folderNames())
        if (name.compare(known, Qt::CaseInsensitive) == 0)
            return true;
    return false;
}

QStringList ShowVersions::versionsFolders(const QString &show)
{
    QStringList folders;
    if (show.isEmpty())
        return folders;
    const QDir parent(QFileInfo(show).absolutePath());
    const QStringList names = parent.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
    // (in the order of the names: the same folder each time)
    for (const QString &known : folderNames())
    {
        for (const QString &name : names)
        {
            const QString folder = parent.filePath(name);
            if (name.compare(known, Qt::CaseInsensitive) == 0 && folders.contains(folder) == false)
                folders.append(folder);
        }
    }
    return folders;
}

QString ShowVersions::versionsFolder(const QString &show, bool create, const QString &language, QString *error)
{
    if (show.isEmpty())
        return QString();
    const QString wanted = folderNameFor(language);
    const QStringList existing = versionsFolders(show);
    for (const QString &folder : existing)
        if (QFileInfo(folder).fileName().compare(wanted, Qt::CaseInsensitive) == 0)
            return folder;
    if (existing.isEmpty() == false)
        return existing.first();
    if (create == false)
        return QString();
    // (only the versions folder is made: never the folder of the show)
    QDir parent(QFileInfo(show).absolutePath());
    if (parent.exists() == false)
    {
        if (error != nullptr)
            *error = tr("The folder of %1 is not there").arg(QDir::toNativeSeparators(show));
        return QString();
    }
    if (parent.mkdir(wanted) == false)
    {
        if (error != nullptr)
            *error = tr("Unable to make the folder %1").arg(QDir::toNativeSeparators(parent.filePath(wanted)));
        return QString();
    }
    return parent.filePath(wanted);
}

bool ShowVersions::isVersionFile(const QString &path, QString *show, QDateTime *time, int *suffix)
{
    if (path.isEmpty())
        return false;
    // (names only: never the disk)
    const QFileInfo info(path);
    const QString folder = info.absolutePath();
    if (isFolderName(QFileInfo(folder).fileName()) == false)
        return false;
    const QRegularExpression any(QStringLiteral("^(.+)") + stampPattern(), QRegularExpression::CaseInsensitiveOption);
    QString showName;
    if (matchName(any, info.fileName(), time, suffix, &showName) == false)
        return false;
    if (show != nullptr)
        *show = QDir(QFileInfo(folder).absolutePath()).filePath(showName + QStringLiteral(".qxw"));
    return true;
}

bool ShowVersions::isVersionName(const QString &fileName, const QString &showName, QDateTime *time, int *suffix)
{
    if (showName.isEmpty())
        return false;
    return matchName(namePattern(showName), fileName, time, suffix);
}

QList<ShowVersions::Entry> ShowVersions::list(const QString &show)
{
    QList<Entry> entries;
    if (show.isEmpty())
        return entries;
    const QRegularExpression pattern = namePattern(QFileInfo(show).completeBaseName());
    for (const QString &folder : versionsFolders(show))
    {
        const QDir dir(folder);
        for (const QFileInfo &info : dir.entryInfoList(QDir::Files | QDir::Hidden, QDir::NoSort))
        {
            Entry entry;
            if (matchName(pattern, info.fileName(), &entry.time, &entry.suffix) == false)
                continue;
            entry.file = info.absoluteFilePath();
            entry.fileTime = info.lastModified();
            entry.size = info.size();
            entries.append(entry);
        }
    }
    std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        if (a.time != b.time)
            return a.time > b.time;
        if (a.suffix != b.suffix)
            return a.suffix > b.suffix;
        if (a.fileTime != b.fileTime)
            return a.fileTime > b.fileTime;
        return a.file < b.file;
    });
    return entries;
}

/*********************************************************************
 * Writing and pruning
 *********************************************************************/

ShowVersions::Previous ShowVersions::readPrevious(const QString &show, bool copyLarge, const QString &language)
{
    Previous previous;
    const QFileInfo info(show);
    if (show.isEmpty() || info.isFile() == false)
        return previous;
    previous.time = info.lastModified();
    previous.size = info.size();
    QFile file(show);
    if (file.open(QIODevice::ReadOnly) == false)
        return previous;
    if (previous.size > largeShow())
    {
        // (never into memory: a copy beside its versions, put in place later)
        previous.head = file.read(kHeadBytes);
        file.close();
        // (w3fix: a show of a newer format: its version is kept on purpose,
        // also with the versions off, once its question is answered)
        if (copyLarge || newerKind(readCreator(previous.head)) == QLatin1String("format"))
        {
            const QString folder = versionsFolder(show, true, language);
            if (folder.isEmpty() == false)
            {
                // (w3fix) a name of its own: a version still waiting for the
                // worker keeps its copy; the leftovers of a session that
                // closed meanwhile go
                removeLeftoverCopies(folder, info.completeBaseName());
                const QString copy = newCopyName(folder, info.completeBaseName());
                {
                    QMutexLocker locker(&hookMutex());
                    pendingCopies().insert(fileKey(copy));
                }
                if (QFile::copy(show, copy))
                    previous.copy = copy;
                else
                    forgetCopy(copy);
            }
        }
    }
    else
    {
        previous.bytes = file.readAll();
        previous.head = previous.bytes.left(kHeadBytes);
    }
    previous.exists = true;
    return previous;
}

void ShowVersions::dropPrevious(const Previous &previous)
{
    // (its own copy only: w3fix)
    if (previous.copy.isEmpty() == false)
    {
        QFile::remove(previous.copy);
        forgetCopy(previous.copy);
    }
}

ShowVersions::Result ShowVersions::keepPrevious(const Job &job, const QByteArray &current)
{
    Result result;
    result.show = job.show;
    result.forced = job.forced;
    result.backup = job.backup;
    const Previous &previous = job.previous;
    if (previous.exists == false)
        return result;
    const bool large = previous.copy.isEmpty() == false || (previous.bytes.isEmpty() && previous.size > largeShow());
    // (Ctrl+S with nothing changed: nothing to keep. w3fix: a large show too,
    // compared here, in the worker)
    if (large == false && previous.bytes == current)
        return result;
    if (large && previous.copy.isEmpty() == false && current.isEmpty() == false && sameContent(previous.copy, current))
    {
        dropPrevious(previous);
        return result;
    }
    auto failed = [&](const QString &error, const QString &logError) {
        dropPrevious(previous);
        result.error = error;
        result.logError = logError;
        qCWarning(lcDtc).noquote() << "version not written:" << QFileInfo(job.show).absoluteFilePath()
                                   << "(" + logError + ")";
        return result;
    };
    if (large && previous.copy.isEmpty())
        return failed(tr("Unable to copy %1").arg(QDir::toNativeSeparators(job.show)),
                      QStringLiteral("a show this large is copied, and the copy failed"));

    QString error;
    const QString folder = versionsFolder(job.show, true, job.language, &error);
    if (folder.isEmpty())
        return failed(error, QStringLiteral("could not make the versions folder beside it"));

    // named after the time it was saved (an invalid or future time: now)
    const QDateTime now = ShowVersions::now();
    // (w3fix: a file saved more than a day after now: the clock went back)
    result.clockBehind = previous.time.isValid() && clockBehind(previous.time, now);
    QDateTime when = previous.time;
    if (when.isValid() == false || when > now.addSecs(60))
        when = now;
    const QString base = QFileInfo(job.show).completeBaseName() + QLatin1Char(' ') + when.toString(stampFormat());
    const QDir dir(folder);
    QString target = dir.filePath(base + QStringLiteral(".qxw"));
    for (int n = 2; QFileInfo::exists(target); n++)
    {
        if (n > 9999)
            return failed(tr("Unable to write %1").arg(QDir::toNativeSeparators(target)),
                          QStringLiteral("every name of that second is taken"));
        target = dir.filePath(base + QStringLiteral(" (") + QString::number(n) + QStringLiteral(").qxw"));
    }

    if (large)
    {
        if (QFile::rename(previous.copy, target) == false)
            return failed(tr("Unable to write %1").arg(QDir::toNativeSeparators(target)),
                          QStringLiteral("could not put the copy of the large show in place"));
        forgetCopy(previous.copy);
    }
    else
    {
        // (whole or not at all: never a half version)
        QSaveFile out(target);
        if (out.open(QIODevice::WriteOnly) == false)
            return failed(tr("Unable to write %1 (%2)").arg(QDir::toNativeSeparators(target), out.errorString()),
                          fileErrorText(out, "could not open it for writing"));
        if (out.write(previous.bytes) != previous.bytes.size())
        {
            const QString text = out.errorString();
            const QString log = fileErrorText(out, "could not write all of it");
            out.cancelWriting();
            return failed(tr("Unable to write %1 (%2)").arg(QDir::toNativeSeparators(target), text), log);
        }
        if (out.commit() == false)
            return failed(tr("Unable to write %1 (%2)").arg(QDir::toNativeSeparators(target), out.errorString()),
                          fileErrorText(out, "could not put it in place"));
    }
    // its time: when the show it keeps was saved
    {
        QFile file(target);
        if (file.open(QIODevice::ReadWrite))
            file.setFileTime(when, QFileDevice::FileModificationTime);
    }
    result.file = target;
    qCInfo(lcDtc).noquote() << "version written:" << QFileInfo(target).absoluteFilePath();

    if (job.prune && result.clockBehind)
    {
        // (w3fix) the clock is behind the show it replaced: what pruning
        // would keep by the day is unknown, nothing goes
        qCInfo(lcDtc).noquote() << "versions not pruned: the clock is behind them (" + now.toString(Qt::ISODate) +
                                       ", the show replaced was saved " + previous.time.toString(Qt::ISODate) + ")";
    }
    else if (job.prune)
    {
        // (w3fix: never the version just written, whatever its name says:
        // what the disk held before this Save)
        result.pruned = prune(job.show, job.keep, job.days, now, &result.toRecycleBin, target);
        if (result.pruned.isEmpty() == false)
            qCInfo(lcDtc).noquote() << "versions pruned:" << result.pruned.count() << "of"
                                    << QFileInfo(job.show).absoluteFilePath()
                                    << (result.toRecycleBin ? "(to the Recycle Bin)" : "(deleted)");
    }
    return result;
}

QStringList ShowVersions::prune(const QString &show, int keep, int days, const QDateTime &now, bool *toRecycleBin,
                                const QString &justWritten)
{
    QStringList removed;
    QList<Entry> entries = list(show);
    // (w3fix) the version just written counts as the newest: it always stays
    if (justWritten.isEmpty() == false)
    {
        const QString written = fileKey(justWritten);
        for (int i = 0; i < entries.count(); i++)
        {
            if (fileKey(entries.at(i).file) == written)
            {
                entries.move(i, 0);
                break;
            }
        }
    }
    const QList<int> taken = toPrune(entries, keep, days, now);
    if (taken.isEmpty() && std::any_of(entries.cbegin(), entries.cend(),
                                       [&now](const Entry &entry) { return clockBehind(entry.time, now); }))
        qCInfo(lcDtc).noquote() << "versions not pruned: the clock is behind them (one is dated after"
                                << now.toString(Qt::ISODate) + ")";
    for (int index : taken)
    {
        const QString file = entries.at(index).file;
        bool trash = false;
        if (discard(file, &trash))
        {
            removed.append(file);
            if (trash && toRecycleBin != nullptr)
                *toRecycleBin = true;
        }
    }
    return removed;
}

QList<int> ShowVersions::toPrune(const QList<Entry> &entries, int keep, int days, const QDateTime &now)
{
    // (w3fix) a version dated more than a day after now: the clock is behind
    // (it went back, or they came from a computer ahead). The newest and
    // the newest of each day are unknown: nothing goes until it is right
    for (const Entry &entry : entries)
        if (clockBehind(entry.time, now))
            return QList<int>();
    keep = qMax(1, keep);
    // (50 at most: the newest $keep always stay)
    const int cap = qMax(kMaxVersions, keep);
    QSet<int> kept;
    for (int i = 0; i < entries.count() && i < keep; i++)
        kept.insert(i);
    // the newest of each day of the last $days days (today one of them):
    // «the show as it was at the end of yesterday's gig». (w3fix: by their
    // time: the version a Save just wrote comes first in the list, whatever
    // its time, and never takes the place of the newest of its day)
    if (days > 0)
    {
        const QDate today = now.date();
        const QDate first = today.addDays(-(days - 1));
        QList<int> byTime;
        for (int i = 0; i < entries.count(); i++)
            byTime.append(i);
        std::stable_sort(byTime.begin(), byTime.end(),
                         [&entries](int a, int b) { return entries.at(a).time > entries.at(b).time; });
        QSet<QDate> seen;
        for (int i : std::as_const(byTime))
        {
            if (kept.size() >= cap)
                break;
            const QDate day = entries.at(i).time.date();
            if (day < first || day > today || seen.contains(day))
                continue;
            seen.insert(day);
            kept.insert(i);
        }
    }
    QList<int> removed;
    for (int i = 0; i < entries.count(); i++)
        if (kept.contains(i) == false)
            removed.append(i);
    return removed;
}

bool ShowVersions::clockBehind(const QDateTime &time, const QDateTime &now)
{
    return time.isValid() && now.isValid() && now.secsTo(time) > kClockSlackSecs;
}

qint64 ShowVersions::largeShow()
{
    return s_largeShow;
}

void ShowVersions::setLargeShowForTest(qint64 bytes)
{
    s_largeShow = bytes > 0 ? bytes : kLargeShow;
}

/*********************************************************************
 * Texts and the Creator
 *********************************************************************/

QString ShowVersions::label(const QDateTime &time, const QDateTime &now, const QLocale &locale)
{
    const QString hm = time.toString(QStringLiteral("HH:mm"));
    const qint64 days = time.date().daysTo(now.date());
    if (days == 0)
        return tr("Today %1").arg(hm);
    if (days == 1)
        return tr("Yesterday %1").arg(hm);
    if (days > 1 && days < 7)
        return locale.toString(time.date(), QStringLiteral("ddd d MMM")) + QStringLiteral(" · ") + hm;
    return locale.toString(time.date(), QStringLiteral("d MMM yyyy")) + QStringLiteral(" · ") + hm;
}

QString ShowVersions::title(const QString &show, const QDateTime &time)
{
    // (no ':' in it: it is a file name too)
    return tr("%1 (version %2)").arg(QFileInfo(show).completeBaseName(), time.toString(QStringLiteral("yyyy-MM-dd HH.mm")));
}

ShowVersions::Creator ShowVersions::readCreator(const QByteArray &head)
{
    Creator creator;
    QXmlStreamReader reader(head);
    if (reader.readNextStartElement() == false || reader.name() != QLatin1String("Workspace"))
        return creator;
    creator.found = true;
    // (on the root element: QLC+ reads only CurrentWindow there)
    const QXmlStreamAttributes attributes = reader.attributes();
    bool ok = false;
    const int format = attributes.value(KXMLDTCFormat).toInt(&ok);
    if (ok && format >= 1)
        creator.format = format;
    const int safety = attributes.value(KXMLDTCSafetyFormat).toInt(&ok);
    if (ok && safety >= 1)
        creator.safetyFormat = safety;
    // (the Creator comes first)
    if (reader.readNextStartElement() && reader.name() == QLatin1String("Creator"))
    {
        while (reader.readNextStartElement())
        {
            if (reader.name() == QLatin1String("Name"))
                creator.name = reader.readElementText().trimmed();
            else if (reader.name() == QLatin1String("Version"))
                creator.version = reader.readElementText().trimmed();
            else
                reader.skipCurrentElement();
        }
    }
    return creator;
}

ShowVersions::Creator ShowVersions::readCreatorOf(const QString &path)
{
    s_creatorReads++;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) == false)
        return Creator();
    return readCreator(file.read(kHeadBytes));
}

QString ShowVersions::newerKind(const Creator &creator)
{
    // (QLC+, a show without a Creator, a damaged one: never)
    if (creator.found == false || creator.name != QLatin1String(APPNAME))
        return QString();
    if (creator.format > KShowFormat || creator.safetyFormat > KShowSafetyFormat)
        return QStringLiteral("format");
    if (creator.version.isEmpty() == false &&
        UpdateChecker::compareVersions(creator.version, QStringLiteral(APPVERSION)) > 0)
        return QStringLiteral("version");
    return QString();
}

bool ShowVersions::newerSafety(const Creator &creator)
{
    return creator.found && creator.name == QLatin1String(APPNAME) && creator.safetyFormat > KShowSafetyFormat;
}

/*********************************************************************
 * The recovery copy of a version open
 *********************************************************************/

QString ShowVersions::recoverySidecar(const QString &copy)
{
    return copy + QStringLiteral(".version");
}

bool ShowVersions::writeRecoverySidecar(const QString &copy, const Origin &origin, QString *error)
{
    QSaveFile file(recoverySidecar(copy));
    const QByteArray text = (origin.show + QLatin1Char('\n') + origin.time.toString(Qt::ISODate) + QLatin1Char('\n')
                             + origin.file + QLatin1Char('\n')).toUtf8();
    if (file.open(QIODevice::WriteOnly) && file.write(text) == text.size() && file.commit())
        return true;
    if (error != nullptr)
        *error = file.errorString();
    return false;
}

void ShowVersions::syncRecoverySidecar(const QString &copy)
{
    const QFileInfo info(copy);
    if (info.isFile() == false)
        return;
    QFile file(recoverySidecar(copy));
    if (file.open(QIODevice::ReadWrite))
        file.setFileTime(info.lastModified(), QFileDevice::FileModificationTime);
}

ShowVersions::Origin ShowVersions::readRecoverySidecar(const QString &copy)
{
    Origin origin;
    const QFileInfo copyInfo(copy);
    const QFileInfo sideInfo(recoverySidecar(copy));
    if (copy.isEmpty() || copyInfo.isFile() == false || sideInfo.isFile() == false)
        return origin;
    // (a stale one: the copy of a plain untitled show written after it)
    if (sideInfo.lastModified() < copyInfo.lastModified().addSecs(-2))
        return origin;
    QFile file(sideInfo.absoluteFilePath());
    if (file.open(QIODevice::ReadOnly) == false)
        return origin;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    const QString show = lines.value(0).trimmed();
    const QDateTime time = QDateTime::fromString(lines.value(1).trimmed(), Qt::ISODate);
    if (show.isEmpty() || time.isValid() == false)
        return origin;
    origin.show = show;
    origin.time = time;
    origin.file = lines.value(2).trimmed();
    origin.showExists = QFileInfo::exists(show);
    return origin;
}

/*********************************************************************
 * The object
 *********************************************************************/

QVariantList ShowVersions::versionList() const
{
    return m_list;
}

bool ShowVersions::listed() const
{
    return m_listed;
}

int ShowVersions::count() const
{
    return int(m_entries.count());
}

QString ShowVersions::show() const
{
    return m_show;
}

QString ShowVersions::showName() const
{
    return m_show.isEmpty() ? QString() : QFileInfo(m_show).completeBaseName();
}

QString ShowVersions::folder() const
{
    return m_folder;
}

QList<ShowVersions::Entry> ShowVersions::entries() const
{
    return m_entries;
}

void ShowVersions::setShow(const QString &show, const QString &current)
{
    if (fileKey(show) == fileKey(m_show))
    {
        // (the same show: only the one ticked)
        if (fileKey(current) != fileKey(m_current))
        {
            m_current = current;
            rebuildList();
            emit changed();
        }
        return;
    }
    m_show = show;
    m_current = current;
    m_entries.clear();
    m_folder.clear();
    // (an untitled show has none: nothing to look for)
    m_listed = show.isEmpty();
    rebuildList();
    emit changed();
    refresh();
}

void ShowVersions::setLanguage(const QString &language)
{
    m_language = language;
}

QString ShowVersions::language() const
{
    return m_language.isNull() ? QLocale().name() : m_language;
}

void ShowVersions::refresh()
{
    // (a result of before this request is of no use any more)
    m_generation++;
    if (m_listing)
    {
        m_listAgain = true;
        return;
    }
    if (m_show.isEmpty())
        return;
    startListing();
}

ShowVersions::Listing ShowVersions::readListing(const QString &show, const QString &language,
                                                const QHash<QString, Cached> &cache)
{
    Listing listing;
    listing.show = show;
    listing.thread = QThread::currentThread();
    const int delay = s_listingDelay;
    if (delay > 0)
        QThread::msleep(ulong(delay));
    s_listings++;
    listing.entries = list(show);
    listing.folder = versionsFolder(show, false, language);
    for (Entry &entry : listing.entries)
    {
        // (read once: a file of the same name, size and time is the same)
        const auto known = cache.constFind(entry.file);
        if (known != cache.constEnd() && known->size == entry.size && known->time == entry.fileTime)
        {
            entry.savedWith = known->savedWith;
            listing.cache.insert(entry.file, *known);
            continue;
        }
        // (a file of the cloud would be downloaded to read it: not read)
        if (isPlaceholder(entry.file))
            continue;
        entry.savedWith = savedWithText(readCreatorOf(entry.file));
        Cached cached;
        cached.size = entry.size;
        cached.time = entry.fileTime;
        cached.savedWith = entry.savedWith;
        listing.cache.insert(entry.file, cached);
    }
    return listing;
}

void ShowVersions::startListing()
{
    m_listing = true;
    const quint64 generation = m_generation;
    const QString show = m_show;
    const QString language = this->language();
    const QHash<QString, Cached> cache = m_cache;
    const QPointer<ShowVersions> self(this);
    m_listPool->start([generation, show, language, cache, self]() {
        Listing listing = readListing(show, language, cache);
        listing.generation = generation;
        // (back in the thread of the window; the object may be gone)
        if (QCoreApplication *app = QCoreApplication::instance())
            QMetaObject::invokeMethod(app, [self, listing]() {
                if (self)
                    self->applyListing(listing);
            }, Qt::QueuedConnection);
    });
}

void ShowVersions::applyListing(const Listing &listing)
{
    m_listing = false;
    m_lastListingThread = listing.thread;
    if (listing.generation != m_generation || fileKey(listing.show) != fileKey(m_show))
    {
        // a newer request came meanwhile: its own result counts
        m_dropped++;
    }
    else
    {
        m_entries = listing.entries;
        m_cache = listing.cache;
        m_folder = listing.folder;
        m_listed = true;
        rebuildList();
        emit changed();
    }
    if (m_listAgain)
    {
        m_listAgain = false;
        if (m_show.isEmpty() == false)
            startListing();
    }
}

void ShowVersions::rebuildList()
{
    const QDateTime now = ShowVersions::now();
    const QString current = fileKey(m_current);
    m_list.clear();
    for (const Entry &entry : std::as_const(m_entries))
    {
        QVariantMap item;
        item.insert(QStringLiteral("file"), entry.file);
        item.insert(QStringLiteral("url"), QUrl::fromLocalFile(entry.file));
        item.insert(QStringLiteral("name"), QFileInfo(entry.file).fileName());
        item.insert(QStringLiteral("time"), entry.time);
        item.insert(QStringLiteral("label"), label(entry.time, now));
        item.insert(QStringLiteral("savedWith"), entry.savedWith);
        item.insert(QStringLiteral("current"), current.isEmpty() == false && fileKey(entry.file) == current);
        m_list.append(item);
    }
}

bool ShowVersions::openFolder()
{
    if (m_folder.isEmpty())
        return false;
    const std::function<bool(const QString &)> open = hook(openFolderHook);
    if (open)
        return open(m_folder);
    // (never a window of the Explorer from the tests)
    if (QStandardPaths::isTestModeEnabled())
        return false;
    return QDesktopServices::openUrl(QUrl::fromLocalFile(m_folder));
}

int ShowVersions::pruneCount(int keep, int days) const
{
    if (m_show.isEmpty() || m_listed == false)
        return 0;
    // (the next Save adds the file it replaces, the newest, which stays)
    QList<Entry> entries = m_entries;
    Entry next;
    next.time = now();
    entries.prepend(next);
    return int(toPrune(entries, keep, days, now()).count());
}

void ShowVersions::keepPreviousAsync(const Job &job, const QByteArray &current)
{
    m_writes++;
    const QPointer<ShowVersions> self(this);
    // (w3fix: the worker's own account of what it still has to write)
    const quint64 id = ++m_nextWrite;
    const std::shared_ptr<PendingWrites> pending = m_pendingWrites;
    {
        QMutexLocker locker(&pending->mutex);
        pending->jobs.append({ id, job.show });
    }
    m_writePool->start([job, current, self, pending, id]() {
        const Result result = keepPrevious(job, current);
        {
            QMutexLocker locker(&pending->mutex);
            for (int i = 0; i < pending->jobs.count(); i++)
            {
                if (pending->jobs.at(i).first == id)
                {
                    pending->jobs.removeAt(i);
                    break;
                }
            }
        }
        if (QCoreApplication *app = QCoreApplication::instance())
            QMetaObject::invokeMethod(app, [self, result]() {
                if (self)
                    self->applyWrite(result);
            }, Qt::QueuedConnection);
    });
}

void ShowVersions::applyWrite(const Result &result)
{
    m_writes = qMax(0, m_writes - 1);
    if (result.file.isEmpty() == false)
        emit versionWritten(result.show, result.file, int(result.pruned.count()));
    else if (result.error.isEmpty() == false)
        emit versionFailed(result.show, result.error, result.logError, result.forced, result.backup);
    // (the list of the show open, with it)
    if (fileKey(result.show) == fileKey(m_show) && (result.file.isEmpty() == false || result.pruned.isEmpty() == false))
        refresh();
}

bool ShowVersions::waitForWrites(int ms)
{
    QElapsedTimer clock;
    clock.start();
    while (m_writes > 0)
    {
        const qint64 left = ms - clock.elapsed();
        if (left <= 0)
            return false;
        m_writePool->waitForDone(int(left));
        QCoreApplication::sendPostedEvents(QCoreApplication::instance(), QEvent::MetaCall);
    }
    return true;
}

bool ShowVersions::waitForListing(int ms)
{
    QElapsedTimer clock;
    clock.start();
    while (m_listing)
    {
        const qint64 left = ms - clock.elapsed();
        if (left <= 0)
            return false;
        m_listPool->waitForDone(int(left));
        QCoreApplication::sendPostedEvents(QCoreApplication::instance(), QEvent::MetaCall);
    }
    return true;
}

/*********************************************************************
 * Hooks
 *********************************************************************/

void ShowVersions::setDiscardHook(const std::function<bool(const QString &)> &discard)
{
    QMutexLocker locker(&hookMutex());
    discardHook() = discard;
}

bool ShowVersions::recycleBinAllowed()
{
    return bool(hook(discardHook)) == false && QStandardPaths::isTestModeEnabled() == false;
}

int ShowVersions::recycleBinCalls()
{
    return s_recycleBinCalls;
}

void ShowVersions::setOpenFolderHook(const std::function<bool(const QString &)> &open)
{
    QMutexLocker locker(&hookMutex());
    openFolderHook() = open;
}

void ShowVersions::setClockForTest(const std::function<QDateTime()> &now)
{
    QMutexLocker locker(&hookMutex());
    clockHook() = now;
}

QDateTime ShowVersions::now()
{
    const std::function<QDateTime()> clock = hook(clockHook);
    return clock ? clock() : QDateTime::currentDateTime();
}

void ShowVersions::setPlaceholderHookForTest(const std::function<bool(const QString &)> &isPlaceholder)
{
    QMutexLocker locker(&hookMutex());
    placeholderHook() = isPlaceholder;
}

void ShowVersions::setListingDelayForTest(int ms)
{
    s_listingDelay = qMax(0, ms);
}

void ShowVersions::setEndWaitForTest(int ms)
{
    s_endWait = ms > 0 ? ms : 5000;
}

QStringList ShowVersions::pendingWritesForTest() const
{
    QStringList shows;
    QMutexLocker locker(&m_pendingWrites->mutex);
    for (const auto &job : std::as_const(m_pendingWrites->jobs))
        shows.append(job.second);
    return shows;
}

int ShowVersions::creatorReadsForTest()
{
    return s_creatorReads;
}

int ShowVersions::listingsForTest()
{
    return s_listings;
}
