/*
  DMX Total Control
  showbackup.cpp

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

#include <QAtomicInt>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QMutex>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QThread>
#include <QTimer>
#include <QWaitCondition>

#include <algorithm>
#include <atomic>
#include <chrono>

#include "showbackup.h"
#include "appsettings.h"
#include "showversions.h"
#include "sessionlog.h"
#include "dtcpaths.h"

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#include <dbt.h>
#include <winioctl.h>
#endif

/*********************************************************************
 * Constants, hooks of the tests
 *********************************************************************/

namespace
{

/** The chunk of a write (a cancel is looked at between two) */
constexpr qint64 kChunk = 1024 * 1024;
/** BackupShared::running while a folder is looked at */
constexpr quint64 kIdentifying = ~quint64(0);
/** The media go at most this fast (the DMX USB output beside them) */
constexpr qint64 kMediaBytesPerSecond = 4 * 1024 * 1024;
/** FAT keeps a file time to 2 s */
constexpr qint64 kTimeSlackMs = 2000;
/** (w6fix) FAT keeps local times: after a change of summer time (or of the
 *  zone of the computer) Windows reads them shifted by whole quarters of an
 *  hour, up to 14 h */
constexpr qint64 kQuarterHourMs = 15 * 60 * 1000;
constexpr qint64 kZoneShiftMaxMs = 14 * 60 * 60 * 1000;
/** The largest file FAT32 keeps */
constexpr qint64 kFatLimit = Q_INT64_C(4294967295);
/** ERROR_PATH_NOT_FOUND (a folder of the path missing, or a path too long
 *  for its drive) */
constexpr quint32 kPathNotFound = 3;
/** (w6fix) What this computer wrote is remembered for the destinations used
 *  last (a destination forgotten only costs a copy kept aside once) */
constexpr int kRecordedDestinations = 16;
/** A drive root's show goes into this folder (never translated: a change
 *  of language never splits it) */
const char *const kRootFolderName = "Shows";

/* the device messages (dbt.h), here so that deviceMessage() is testable */
constexpr unsigned kWmDeviceChange = 0x0219;
constexpr quintptr kDbtDeviceArrival = 0x8000;
constexpr int kDbtDevTypVolume = 2;

std::atomic<int> s_delayMs { 0 };
std::atomic<bool> s_delayIgnoresCancel { false };
std::atomic<qint64> s_failAfter { -1 };
std::atomic<bool> s_failLeavesPart { false };
std::atomic<QAtomicInt *> s_showCounter { nullptr };
std::atomic<QAtomicInt *> s_mediaCounter { nullptr };
std::atomic<int> s_retryMs { 60000 };
std::atomic<int> s_notRespondingMs { 20000 };
std::atomic<int> s_liveWorkers { 0 };
std::atomic<int> s_systemCalls { 0 };
std::atomic<bool> s_volumesInjected { false };
std::atomic<quint32> s_failCode { 0 };
std::atomic<int> s_chunkDelayMs { 0 };

QMutex &testVolumesMutex()
{
    static QMutex mutex;
    return mutex;
}

/** (w6fix) The kind of the failure of the fail hook, the file it is for */
QString &testFailKind()
{
    static QString kind = QStringLiteral("full");
    return kind;
}

QString &testFailFile()
{
    static QString file;
    return file;
}

QList<ShowBackup::Volume> &testVolumes()
{
    static QList<ShowBackup::Volume> volumes;
    return volumes;
}

qint64 steadyMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

/** A path with '/' and without «.» or «..» */
QString cleanPath(const QString &path)
{
    return QDir::cleanPath(QDir::fromNativeSeparators(path));
}

/** A path as one key (any case on Windows) */
QString pathKey(const QString &path)
{
#if defined(Q_OS_WIN)
    return cleanPath(path).toCaseFolded();
#else
    return cleanPath(path);
#endif
}

QString nativePath(const QString &path)
{
    return QDir::toNativeSeparators(path);
}

/** The name of the file of $path (strings only) */
QString fileNameOf(const QString &path)
{
    const QString clean = cleanPath(path);
    return clean.mid(clean.lastIndexOf(QLatin1Char('/')) + 1);
}

/** Its folder (strings only: never the disk) */
QString parentOf(const QString &path)
{
    const QString clean = cleanPath(path);
    const int slash = int(clean.lastIndexOf(QLatin1Char('/')));
    return slash < 0 ? QString() : clean.left(slash);
}

/** $folder/$name, a root («E:/») without a double '/' */
QString joinPath(const QString &folder, const QString &name)
{
    QString root = cleanPath(folder);
    if (name.isEmpty())
        return root;
    if (root.endsWith(QLatin1Char('/')) == false)
        root += QLatin1Char('/');
    return root + name;
}

qint64 modifiedMs(const QFileInfo &info)
{
    return info.lastModified().toMSecsSinceEpoch();
}

QByteArray sha1Of(const QByteArray &bytes)
{
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha1);
}

/** FAT or exFAT: no atomic replace (the rename aside) */
bool isFat(const QString &fileSystem)
{
    return fileSystem.startsWith(QLatin1String("FAT"), Qt::CaseInsensitive) ||
           fileSystem.compare(QLatin1String("exFAT"), Qt::CaseInsensitive) == 0;
}

/** (w6fix) FAT, FAT12, FAT16, FAT32, not exFAT: files of 4 GB at most, and
 *  local times without their zone (exFAT keeps files of any size, and the
 *  offset of its times) */
bool isOldFat(const QString &fileSystem)
{
    return fileSystem.startsWith(QLatin1String("FAT"), Qt::CaseInsensitive);
}

/** (w6fix) The same time of a file on a drive of $fileSystem: 2 s apart at
 *  most (FAT keeps 2 s); on FAT also a whole number of quarters of an hour
 *  apart, up to 14 h: it keeps local times, and Windows reads them with the
 *  zone of today (after a change of summer time, in another zone) */
bool sameTime(qint64 a, qint64 b, const QString &fileSystem)
{
    const qint64 apart = qAbs(a - b);
    if (apart <= kTimeSlackMs)
        return true;
    if (isOldFat(fileSystem) == false || apart > kZoneShiftMaxMs + kTimeSlackMs)
        return false;
    const qint64 rest = apart % kQuarterHourMs;
    return rest <= kTimeSlackMs || kQuarterHourMs - rest <= kTimeSlackMs;
}

/** A show file whose end is there (its last element) */
bool endsWithWorkspace(const QString &path)
{
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) == false)
        return false;
    const qint64 size = file.size();
    if (size > 64)
        file.seek(size - 64);
    return file.readAll().trimmed().endsWith("</Workspace>");
}

/** The spool of the copy of $key (a show) in $appData: <base>.qxw (its
 *  bytes), <base>.json (its files) */
QString spoolBaseOf(const QString &appData, const QString &key)
{
    const QByteArray hash = QCryptographicHash::hash(key.toUtf8(), QCryptographicHash::Sha1).toHex().left(16);
    return appData + QStringLiteral("/backup/pending/") + QString::fromLatin1(hash);
}

} // namespace

/*********************************************************************
 * Errors of the file system
 *********************************************************************/

namespace
{

struct FileError
{
    quint32 code = 0;
    /** "full", "writeProtected", "denied", "inUse", "tooLarge", "gone",
     *  "readShow", "readSource" (a media file here couldn't be read),
     *  "cancelled", "other" */
    QString kind;
    /** The system's text (its language) */
    QString message;
    /** The file (its name) */
    QString file;
};

#if defined(Q_OS_WIN)
QString systemMessage(DWORD code)
{
    wchar_t *buffer = nullptr;
    const DWORD length = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                                        FORMAT_MESSAGE_IGNORE_INSERTS,
                                        nullptr, code, 0, reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);
    QString text;
    if (length > 0 && buffer != nullptr)
        text = QString::fromWCharArray(buffer, int(length)).trimmed();
    if (buffer != nullptr)
        LocalFree(buffer);
    return text;
}

QString kindOf(DWORD code)
{
    switch (code)
    {
    case ERROR_DISK_FULL:
    case ERROR_HANDLE_DISK_FULL:
        return QStringLiteral("full");
    case ERROR_WRITE_PROTECT:
        return QStringLiteral("writeProtected");
    case ERROR_ACCESS_DENIED:
        return QStringLiteral("denied");
    case ERROR_SHARING_VIOLATION:
    case ERROR_LOCK_VIOLATION:
        return QStringLiteral("inUse");
    case ERROR_FILE_TOO_LARGE:
        return QStringLiteral("tooLarge");
    case ERROR_OPERATION_ABORTED:
        return QStringLiteral("cancelled");
    case ERROR_NOT_READY:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_DEV_NOT_EXIST:
    case ERROR_BAD_NETPATH:
    case ERROR_NETNAME_DELETED:
    case ERROR_UNEXP_NET_ERR:
    case ERROR_DEVICE_NOT_CONNECTED:
        return QStringLiteral("gone");
    default:
        return QStringLiteral("other");
    }
}

FileError lastError(const QString &file)
{
    const DWORD code = GetLastError();
    FileError error;
    error.code = code;
    error.kind = kindOf(code);
    error.message = systemMessage(code);
    error.file = fileNameOf(file);
    return error;
}

/** $path for the file calls of Windows. (w6fix) An absolute one as
 *  «\\?\E:\…» or «\\?\UNC\server\share\…», which lifts the 260 characters
 *  of a path (the program says nothing of long paths in its manifest; Qt
 *  does the same for its own calls): a deep folder of the stick, a share
 *  of the backup laptop, the .dtcpart and the names kept aside */
std::wstring wide(const QString &path)
{
    if (path.startsWith(QLatin1String("\\\\?\\")) || path.startsWith(QLatin1String("//?/")))
        return nativePath(path).toStdWString();
    const QString clean = cleanPath(path);
    const QString native = nativePath(clean);
    if (clean.startsWith(QLatin1String("//")))
        return (QStringLiteral("\\\\?\\UNC\\") + native.mid(2)).toStdWString();
    if (clean.size() >= 3 && clean.at(1) == QLatin1Char(':') && clean.at(2) == QLatin1Char('/'))
        return (QStringLiteral("\\\\?\\") + native).toStdWString();
    return native.toStdWString();
}
#endif

FileError fileError(const QString &kind, const QString &message, const QString &file)
{
    FileError error;
    error.kind = kind;
    error.message = message;
    error.file = fileNameOf(file);
    return error;
}

bool moveFile(const QString &from, const QString &to, bool replace, FileError *error)
{
#if defined(Q_OS_WIN)
    const DWORD flags = (replace ? MOVEFILE_REPLACE_EXISTING : 0) | MOVEFILE_WRITE_THROUGH;
    if (MoveFileExW(wide(from).c_str(), wide(to).c_str(), flags))
        return true;
    if (error != nullptr)
        *error = lastError(to);
    return false;
#else
    if (replace && QFile::exists(to))
        QFile::remove(to);
    QFile file(from);
    if (file.rename(to))
        return true;
    if (error != nullptr)
        *error = fileError(QStringLiteral("other"), file.errorString(), to);
    return false;
#endif
}

bool removeFile(const QString &path)
{
#if defined(Q_OS_WIN)
    return DeleteFileW(wide(path).c_str()) != FALSE;
#else
    return QFile::remove(path);
#endif
}

/** The folder $path (its parent there), FAT or not */
bool makeFolder(const QString &path, FileError *error)
{
    if (QFileInfo(path).isDir())
        return true;
#if defined(Q_OS_WIN)
    if (CreateDirectoryW(wide(path).c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS)
        return true;
    if (error != nullptr)
        *error = lastError(path);
    return false;
#else
    if (QDir().mkdir(path))
        return true;
    if (error != nullptr)
        *error = fileError(QStringLiteral("other"), QString(), path);
    return false;
#endif
}

/** A file written in the second folder: <name>.dtcpart, written whole and
 *  flushed before it takes its place */
class OutFile
{
public:
    ~OutFile()
    {
        abandon(false);
    }

    bool open(const QString &path, FileError *error)
    {
        m_path = path;
#if defined(Q_OS_WIN)
        m_handle = CreateFileW(wide(path).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (m_handle != INVALID_HANDLE_VALUE)
            return true;
        *error = lastError(path);
        return false;
#else
        m_file.setFileName(path);
        if (m_file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return true;
        *error = fileError(QStringLiteral("other"), m_file.errorString(), path);
        return false;
#endif
    }

    bool write(const char *data, qint64 size, FileError *error)
    {
#if defined(Q_OS_WIN)
        while (size > 0)
        {
            DWORD written = 0;
            const DWORD piece = DWORD(qMin<qint64>(size, kChunk));
            if (WriteFile(m_handle, data, piece, &written, nullptr) == FALSE || written == 0)
            {
                *error = lastError(m_path);
                return false;
            }
            data += written;
            size -= written;
        }
        return true;
#else
        if (m_file.write(data, size) == size)
            return true;
        *error = fileError(QStringLiteral("other"), m_file.errorString(), m_path);
        return false;
#endif
    }

    /** Its modification time ($ms since 1970) */
    void setModified(qint64 ms)
    {
#if defined(Q_OS_WIN)
        // (100 ns since 1601)
        const quint64 ticks = (quint64(ms) + Q_UINT64_C(11644473600000)) * 10000;
        FILETIME time;
        time.dwLowDateTime = DWORD(ticks & 0xFFFFFFFF);
        time.dwHighDateTime = DWORD(ticks >> 32);
        SetFileTime(m_handle, nullptr, nullptr, &time);
#else
        m_file.setFileTime(QDateTime::fromMSecsSinceEpoch(ms), QFileDevice::FileModificationTime);
#endif
    }

    /** On the device, closed */
    bool finish(FileError *error)
    {
#if defined(Q_OS_WIN)
        const bool flushed = FlushFileBuffers(m_handle) != FALSE;
        if (flushed == false)
            *error = lastError(m_path);
        CloseHandle(m_handle);
        m_handle = INVALID_HANDLE_VALUE;
        return flushed;
#else
        const bool ok = m_file.flush();
        if (ok == false)
            *error = fileError(QStringLiteral("other"), m_file.errorString(), m_path);
        m_file.close();
        return ok;
#endif
    }

    /** Closed (and removed: $remove) */
    void abandon(bool remove)
    {
#if defined(Q_OS_WIN)
        if (m_handle != INVALID_HANDLE_VALUE)
        {
            CloseHandle(m_handle);
            m_handle = INVALID_HANDLE_VALUE;
        }
#else
        if (m_file.isOpen())
            m_file.close();
#endif
        if (remove && m_path.isEmpty() == false)
            removeFile(m_path);
    }

private:
    QString m_path;
#if defined(Q_OS_WIN)
    HANDLE m_handle = INVALID_HANDLE_VALUE;
#else
    QFile m_file;
#endif
};

} // namespace

/*********************************************************************
 * The volumes of this computer
 *********************************************************************/

namespace
{

#if defined(Q_OS_WIN)
QStringList systemMountPoints(const QString &guid)
{
    std::wstring name = guid.toStdWString();
    if (name.empty() || name.back() != L'\\')
        name.push_back(L'\\');
    std::vector<wchar_t> buffer(512);
    DWORD length = 0;
    if (GetVolumePathNamesForVolumeNameW(name.c_str(), buffer.data(), DWORD(buffer.size()), &length) == FALSE)
    {
        if (GetLastError() != ERROR_MORE_DATA || length == 0)
            return QStringList();
        buffer.resize(length);
        if (GetVolumePathNamesForVolumeNameW(name.c_str(), buffer.data(), DWORD(buffer.size()), &length) == FALSE)
            return QStringList();
    }
    QStringList mounts;
    for (const wchar_t *p = buffer.data(); *p != 0; p += wcslen(p) + 1)
        mounts.append(cleanPath(QString::fromWCharArray(p)));
    // (its drive letter first)
    std::stable_sort(mounts.begin(), mounts.end(), [](const QString &a, const QString &b) {
        return a.size() < b.size();
    });
    return mounts;
}

bool systemVolumeInformation(const std::wstring &root, QString *label, QString *fileSystem)
{
    wchar_t name[MAX_PATH + 1] = { 0 };
    wchar_t system[MAX_PATH + 1] = { 0 };
    if (GetVolumeInformationW(root.c_str(), name, MAX_PATH + 1, nullptr, nullptr, nullptr, system, MAX_PATH + 1) == FALSE)
        return false;
    if (label != nullptr)
        *label = QString::fromWCharArray(name);
    if (fileSystem != nullptr)
        *fileSystem = QString::fromWCharArray(system);
    return true;
}

QList<ShowBackup::Volume> systemVolumes()
{
    QList<ShowBackup::Volume> volumes;
    wchar_t name[MAX_PATH + 1] = { 0 };
    HANDLE find = FindFirstVolumeW(name, MAX_PATH + 1);
    if (find == INVALID_HANDLE_VALUE)
        return volumes;
    do
    {
        ShowBackup::Volume volume;
        volume.guid = QString::fromWCharArray(name);
        const UINT type = GetDriveTypeW(name);
        // (local volumes only: never a network drive, never a disc)
        if (type == DRIVE_REMOTE || type == DRIVE_CDROM || type == DRIVE_NO_ROOT_DIR)
            continue;
        const QStringList mounts = systemMountPoints(volume.guid);
        if (mounts.isEmpty())
            continue;
        volume.root = mounts.first();
        volume.removable = type == DRIVE_REMOVABLE;
        // (a card reader without its card: no label, skipped)
        if (systemVolumeInformation(name, &volume.label, &volume.fileSystem) == false)
            continue;
        volumes.append(volume);
    } while (FindNextVolumeW(find, name, MAX_PATH + 1));
    FindVolumeClose(find);
    return volumes;
}

/** What $folder is on: its volume (identity, label, root, file system),
 *  the folder below the root; a network path: $network, nothing more */
bool systemIdentify(const QString &folder, ShowBackup::Volume *volume, QString *relative, bool *network)
{
    const QString native = nativePath(cleanPath(folder));
    if (native.startsWith(QLatin1String("\\\\")))
    {
        *network = true;
        return true;
    }
    wchar_t root[MAX_PATH + 1] = { 0 };
    if (GetVolumePathNameW(native.toStdWString().c_str(), root, MAX_PATH + 1) == FALSE)
        return false;
    const UINT type = GetDriveTypeW(root);
    if (type == DRIVE_REMOTE)
    {
        *network = true;
        return true;
    }
    wchar_t guid[MAX_PATH + 1] = { 0 };
    if (GetVolumeNameForVolumeMountPointW(root, guid, MAX_PATH + 1) == FALSE)
        return false;
    volume->guid = QString::fromWCharArray(guid);
    volume->root = cleanPath(QString::fromWCharArray(root));
    volume->removable = type == DRIVE_REMOVABLE;
    systemVolumeInformation(root, &volume->label, &volume->fileSystem);
    *relative = ShowBackup::relativeUnder(folder, volume->root);
    return true;
}

QString systemFileSystem(const QString &folder)
{
    const QString native = nativePath(cleanPath(folder));
    if (native.startsWith(QLatin1String("\\\\")))
        return QString();
    wchar_t root[MAX_PATH + 1] = { 0 };
    if (GetVolumePathNameW(native.toStdWString().c_str(), root, MAX_PATH + 1) == FALSE)
        return QString();
    QString fileSystem;
    systemVolumeInformation(root, nullptr, &fileSystem);
    return fileSystem;
}
#else
QList<ShowBackup::Volume> systemVolumes()
{
    QList<ShowBackup::Volume> volumes;
    for (const QStorageInfo &storage : QStorageInfo::mountedVolumes())
    {
        if (storage.isValid() == false || storage.isReady() == false)
            continue;
        ShowBackup::Volume volume;
        volume.guid = QString::fromUtf8(storage.device());
        volume.label = storage.name();
        volume.root = cleanPath(storage.rootPath());
        volume.fileSystem = QString::fromUtf8(storage.fileSystemType());
        volumes.append(volume);
    }
    return volumes;
}

QStringList systemMountPoints(const QString &guid)
{
    QStringList mounts;
    for (const ShowBackup::Volume &volume : systemVolumes())
    {
        if (volume.guid == guid)
            mounts.append(volume.root);
    }
    return mounts;
}

bool systemIdentify(const QString &folder, ShowBackup::Volume *volume, QString *relative, bool *network)
{
    if (cleanPath(folder).startsWith(QLatin1String("//")))
    {
        *network = true;
        return true;
    }
    const QStorageInfo storage(folder);
    if (storage.isValid() == false)
        return false;
    volume->guid = QString::fromUtf8(storage.device());
    volume->label = storage.name();
    volume->root = cleanPath(storage.rootPath());
    volume->fileSystem = QString::fromUtf8(storage.fileSystemType());
    *relative = ShowBackup::relativeUnder(folder, volume->root);
    return true;
}

QString systemFileSystem(const QString &folder)
{
    return QString::fromUtf8(QStorageInfo(folder).fileSystemType());
}
#endif

/** The volume of the table of a test that $path is on (the longest root) */
bool testVolumeOf(const QString &path, ShowBackup::Volume *found)
{
    QMutexLocker locker(&testVolumesMutex());
    int best = -1;
    for (const ShowBackup::Volume &volume : std::as_const(testVolumes()))
    {
        if (volume.root.isEmpty())
            continue;
        const bool on = pathKey(path) == pathKey(volume.root) ||
                        ShowBackup::relativeUnder(path, volume.root).isEmpty() == false;
        if (on && volume.root.size() > best)
        {
            best = int(volume.root.size());
            *found = volume;
        }
    }
    return best >= 0;
}

ShowBackup::VolumeLookup testLookup()
{
    ShowBackup::VolumeLookup lookup;
    lookup.mountPoints = [](const QString &guid) {
        QMutexLocker locker(&testVolumesMutex());
        QStringList mounts;
        for (const ShowBackup::Volume &volume : std::as_const(testVolumes()))
        {
            if (volume.guid == guid && volume.root.isEmpty() == false)
                mounts.append(volume.root);
        }
        return mounts;
    };
    lookup.volumes = []() {
        QMutexLocker locker(&testVolumesMutex());
        return testVolumes();
    };
    lookup.isFolder = [](const QString &folder) { return QFileInfo(folder).isDir(); };
    return lookup;
}

ShowBackup::VolumeLookup currentLookup()
{
    return s_volumesInjected ? testLookup() : ShowBackup::systemLookup();
}

bool identifyFolder(const QString &folder, ShowBackup::Volume *volume, QString *relative, bool *network)
{
    if (s_volumesInjected == false)
    {
        s_systemCalls++;
        return systemIdentify(folder, volume, relative, network);
    }
    if (cleanPath(folder).startsWith(QLatin1String("//")))
    {
        *network = true;
        return true;
    }
    if (testVolumeOf(folder, volume) == false)
        return false;
    *relative = ShowBackup::relativeUnder(folder, volume->root);
    return true;
}

QString fileSystemOf(const QString &folder)
{
    if (s_volumesInjected == false)
    {
        s_systemCalls++;
        return systemFileSystem(folder);
    }
    ShowBackup::Volume volume;
    return testVolumeOf(folder, &volume) ? volume.fileSystem : QStringLiteral("NTFS");
}

} // namespace

ShowBackup::VolumeLookup ShowBackup::systemLookup()
{
    VolumeLookup lookup;
    lookup.mountPoints = [](const QString &guid) {
        s_systemCalls++;
        return systemMountPoints(guid);
    };
    lookup.volumes = []() {
        s_systemCalls++;
        return systemVolumes();
    };
    lookup.isFolder = [](const QString &folder) { return QFileInfo(folder).isDir(); };
    return lookup;
}

/*********************************************************************
 * What the GUI and the worker share
 *********************************************************************/

/** A copy to make: one per show (but the one being made) */
struct BackupJob
{
    quint64 serial = 0;
    /** The show (absolute, '/') and its key */
    QString show;
    QString key;
    /** The bytes of its Save; empty: its spool, else its file (the start,
     *  «Copiar ahora») */
    QByteArray bytes;
    QString spool;
    /** Its files under its folder (absolute paths) */
    QStringList companions;
    bool saveFailed = false;
    /** Its show file is in the second folder */
    bool showDone = false;
    /** Waiting or failing: tried again on a retry */
    bool blocked = false;
    /** Its media wait for the end of show mode («Copiar ahora») */
    bool mediaHeld = false;
};

struct BackupConfig
{
    ShowBackup::Recorded recorded;
    bool media = true;
    bool showMode = false;
    QString appData;
    /** «cambiado en otro ordenador», in the language of the program */
    QString asideWords;
};

/** What the worker tells the GUI */
struct BackupEvent
{
    enum Kind
    {
        Busy,
        Progress,
        ShowCopied,
        Done,
        Held,
        Blocked,
        Inside,
        Dropped,
        Identified,
        VolumeFound,
        Foreign,
        Restored,
        Cancelled
    };
    Kind kind = Busy;
    /** The job it is of */
    quint64 serial = 0;
    /** Of a show file written during the media of another copy: that one
     *  is still being made */
    bool background = false;
    QString show;
    QString file;
    QString destination;
    QString folder;
    qreal progress = -1;
    /** Blocked: "waiting" or "failing"; its reason (Destination::reason) */
    QString state;
    QString reason;
    QString label;
    FileError error;
    QString aside;
    int media = 0;
    bool saveFailed = false;
    /** Identified */
    bool identified = false;
    bool network = false;
    ShowBackup::Volume volume;
    QString relative;
};

struct BackupShared
{
    QMutex mutex;
    QWaitCondition wake;
    /** Closing: everything stops (the worker touches nothing of the
     *  program any more) */
    std::atomic<bool> cancel { false };
    /** Closing: the show files left first, no media, then the end */
    bool finishing = false;
    /** Every blocked copy tried again */
    bool retry = false;
    /** «Copiar ahora»: the media also in show mode */
    std::atomic<bool> mediaNow { false };
    /** (w6fix) Show mode now (config.showMode, read between two chunks of a
     *  media file: switched on during a copy, the media stop) */
    std::atomic<bool> showMode { false };
    QList<BackupJob> jobs;
    quint64 nextSerial = 1;
    /** The copy being made (its serial), 0: none */
    quint64 running = 0;
    BackupConfig config;
    /** A folder to look at (what it is on), empty: none */
    QString identify;
    ShowBackup *receiver = nullptr;
    /** When the worker last moved (steady ms), -1: idle */
    std::atomic<qint64> lastProgress { -1 };
#if defined(Q_OS_WIN)
    std::atomic<HANDLE> thread { nullptr };
#endif

    ~BackupShared()
    {
#if defined(Q_OS_WIN)
        if (HANDLE handle = thread.exchange(nullptr))
            CloseHandle(handle);
#endif
    }

    /** $event to the GUI (nothing once closing) */
    void post(const BackupEvent &event)
    {
        QMutexLocker locker(&mutex);
        postLocked(event);
    }
    /** The same, $mutex held */
    void postLocked(const BackupEvent &event)
    {
        if (receiver == nullptr || cancel)
            return;
        ShowBackup *to = receiver;
        QMetaObject::invokeMethod(to, [to, event]() { to->apply(event); }, Qt::QueuedConnection);
    }

    /** Wakes a hung write (a stick that doesn't answer): most drivers end
     *  it with ERROR_OPERATION_ABORTED */
    void cancelIo()
    {
#if defined(Q_OS_WIN)
        if (HANDLE handle = thread.load())
            CancelSynchronousIo(handle);
#endif
    }
};

/*********************************************************************
 * The worker
 *********************************************************************/

namespace
{

/** What a copy came to */
enum class Outcome
{
    Done,
    /** The show file is there, its media aren't (closing) */
    Partial,
    /** Its media wait for the end of show mode */
    Held,
    Blocked,
    Inside,
    Dropped,
    Cancelled
};

/** What this computer wrote in the second folder, per file (to never
 *  write over a change of another computer) */
struct Record
{
    qint64 size = -1;
    qint64 modified = 0;
    QByteArray sha1;
    /** (w6fix) A media file: the time of the file here it was copied from
     *  (0: not known) */
    qint64 source = 0;
    /** Of the .dtcpart being written */
    qint64 partSize = -1;
    QByteArray partSha1;
};

struct WriteResult
{
    bool ok = false;
    bool cancelled = false;
    /** (w6fix) A media file stopped: show mode came on (it waits for its
     *  end; the copy there as it was) */
    bool held = false;
    FileError error;
};

/** (w6fix) A failure of one media file alone (too large for the drive, open
 *  in another program, unreadable here): the others go */
bool failsAlone(const FileError &error)
{
    return error.kind == QLatin1String("tooLarge") || error.kind == QLatin1String("inUse") ||
           error.kind == QLatin1String("readSource");
}

class BackupWorker
{
public:
    explicit BackupWorker(const std::shared_ptr<BackupShared> &shared)
        : m_shared(shared)
    {
    }

    void run();

private:
    bool cancelled() const
    {
        return m_shared->cancel;
    }
    void touch()
    {
        m_shared->lastProgress = steadyMs();
    }
    /** (w6fix) The media wait now: show mode, without «Copiar ahora» (read
     *  as it is now, also during a copy) */
    bool mediaMustWait() const
    {
        return m_shared->showMode && m_shared->mediaNow == false;
    }
    /** A job to do now ($index), or false (wait) */
    int pick() const;
    void process(BackupJob job, bool showOnly);
    Outcome copy(BackupJob &job, bool showOnly, BackupEvent *result);
    Outcome failure(const FileError &error, BackupEvent *result);
    bool findFolder(BackupEvent *result);
    bool inside(const QString &show) const;
    bool readShow(const BackupJob &job, QByteArray *bytes, FileError *error) const;
    WriteResult writeFile(const QString &final, const QByteArray *bytes, const QString &source, bool isShow,
                          qint64 modified, const QString &show);
    bool putInPlace(const QString &part, const QString &final, bool fat, FileError *error);
    void promote(const QString &final, bool isShow);
    /** The show files of the copies that wait, before the media of the
     *  one being made (a Save during its media) */
    void serviceShows();
    /** Waits $ms (the media's rate), the show files that come meanwhile */
    void pause(qint64 ms, bool media);
    void testDelay();
    /** (a test) A chunk of a media file on a slow drive */
    void slowChunk();
    void spool(const BackupJob &job);
    void identify(const QString &folder);
    QString recordKey(const QString &final) const;
    /** (w6fix) The destination of the records: the identity of the volume
     *  and the folder below its root; a network path (or a folder whose
     *  volume isn't known yet): the folder */
    QString destinationKey() const;
    void loadRecords();
    void saveRecords();

    std::shared_ptr<BackupShared> m_shared;
    BackupConfig m_config;
    ShowBackup::VolumeLookup m_lookup;
    /** The second folder now ('/'), the file system of its volume */
    QString m_root;
    QString m_fileSystem;
    /** What this computer wrote in the destination now (m_recordsKey) */
    QHash<QString, Record> m_records;
    QString m_recordsKey;
    bool m_recordsLoaded = false;
    /** (w6fix) Every destination's (backup/written.json), read once */
    QJsonObject m_destinations;
    bool m_destinationsLoaded = false;
    /** The copy being made: its serial (serviceShows leaves it) */
    quint64 m_current = 0;
    bool m_servicing = false;
    qint64 m_lastProgressEvent = 0;
    /** The job the events said now are of */
    quint64 m_eventSerial = 0;
    bool m_eventBackground = false;
};

void BackupWorker::run()
{
    s_liveWorkers++;
#if defined(Q_OS_WIN)
    // Windows never shows its own «no disk in the drive» box for this
    // thread; it runs at background priority (processor and disk): the
    // output of the show goes first
    SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, nullptr);
    SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
    m_shared->thread = OpenThread(THREAD_TERMINATE, FALSE, GetCurrentThreadId());
#endif
    for (;;)
    {
        BackupJob job;
        QString folder;
        bool showOnly = false;
        {
            QMutexLocker locker(&m_shared->mutex);
            int index = -1;
            for (;;)
            {
                if (m_shared->cancel)
                {
                    s_liveWorkers--;
                    return;
                }
                m_config = m_shared->config;
                showOnly = m_shared->finishing;
                if (m_shared->retry)
                {
                    m_shared->retry = false;
                    for (BackupJob &waiting : m_shared->jobs)
                        waiting.blocked = false;
                }
                if (m_shared->identify.isEmpty() == false && m_shared->finishing == false)
                {
                    folder = m_shared->identify;
                    m_shared->identify.clear();
                    // (busy until its answer is posted)
                    m_shared->running = kIdentifying;
                    break;
                }
                index = pick();
                if (index >= 0)
                    break;
                if (m_shared->finishing)
                {
                    s_liveWorkers--;
                    return;
                }
                // (nothing to do now: «Copiar ahora» was for these)
                m_shared->mediaNow = false;
                bool blocked = false;
                for (const BackupJob &waiting : std::as_const(m_shared->jobs))
                    blocked = blocked || waiting.blocked;
                if (blocked)
                {
                    // (every 60 s a blocked copy is tried again)
                    if (m_shared->wake.wait(&m_shared->mutex, QDeadlineTimer(s_retryMs.load())) == false)
                        m_shared->retry = true;
                }
                else
                {
                    m_shared->wake.wait(&m_shared->mutex);
                }
            }
            if (index >= 0)
            {
                job = m_shared->jobs.at(index);
                m_shared->running = job.serial;
            }
        }
        m_lookup = currentLookup();
        if (folder.isEmpty() == false)
            identify(folder);
        else
            process(job, showOnly);
    }
}

int BackupWorker::pick() const
{
    for (int i = 0; i < m_shared->jobs.size(); i++)
    {
        const BackupJob &job = m_shared->jobs.at(i);
        if (job.blocked)
            continue;
        // (closing: the show files only)
        if (m_shared->finishing)
        {
            if (job.showDone == false)
                return i;
            continue;
        }
        if (job.mediaHeld && m_config.showMode && m_shared->mediaNow == false)
            continue;
        return i;
    }
    return -1;
}

void BackupWorker::process(BackupJob job, bool showOnly)
{
    touch();
    const bool background = m_servicing;
    if (background == false)
    {
        m_current = job.serial;
        BackupEvent busy;
        busy.kind = BackupEvent::Busy;
        busy.serial = job.serial;
        busy.show = job.show;
        m_shared->post(busy);
    }
    BackupEvent result;
    result.serial = job.serial;
    result.background = background;
    result.show = job.show;
    result.saveFailed = job.saveFailed;
    m_eventSerial = job.serial;
    m_eventBackground = background;
    Outcome outcome = copy(job, showOnly, &result);
    if (outcome == Outcome::Cancelled && cancelled() == false)
    {
        // (w6fix: only closing cancels; anything else is a failure, never a
        // copy tried again at once, in a loop)
        outcome = Outcome::Blocked;
        result.state = QStringLiteral("failing");
        if (result.error.kind.isEmpty())
            result.error = fileError(QStringLiteral("cancelled"), QString(), job.show);
    }
    if (outcome == Outcome::Cancelled || cancelled())
        return;
    // (what waits keeps its bytes and its files on this computer: the next
    // start tries again from them; never over the spool of a newer Save)
    if (outcome == Outcome::Blocked || outcome == Outcome::Held || outcome == Outcome::Partial)
        spool(job);
    switch (outcome)
    {
    case Outcome::Done:
        result.kind = BackupEvent::Done;
        break;
    case Outcome::Held:
        result.kind = BackupEvent::Held;
        break;
    case Outcome::Blocked:
        result.kind = BackupEvent::Blocked;
        break;
    case Outcome::Inside:
        result.kind = BackupEvent::Inside;
        break;
    case Outcome::Dropped:
        result.kind = BackupEvent::Dropped;
        break;
    case Outcome::Partial:
    case Outcome::Cancelled:
        break;
    }
    QMutexLocker locker(&m_shared->mutex);
    for (int i = 0; i < m_shared->jobs.size(); i++)
    {
        BackupJob &entry = m_shared->jobs[i];
        if (entry.serial != job.serial)
            continue;
        switch (outcome)
        {
        case Outcome::Done:
        case Outcome::Inside:
        case Outcome::Dropped:
            m_shared->jobs.removeAt(i);
            break;
        case Outcome::Blocked:
            entry.blocked = true;
            entry.showDone = job.showDone;
            break;
        case Outcome::Held:
        case Outcome::Partial:
            entry.showDone = true;
            entry.mediaHeld = outcome == Outcome::Held;
            // (its bytes are in the second folder)
            entry.bytes.clear();
            break;
        case Outcome::Cancelled:
            break;
        }
        break;
    }
    // (told before it is idle: a test waiting for it sees its answer)
    if (outcome != Outcome::Partial)
        m_shared->postLocked(result);
    if (background == false)
    {
        m_shared->running = 0;
        m_shared->lastProgress = -1;
    }
}

Outcome BackupWorker::failure(const FileError &error, BackupEvent *result)
{
    // (w6fix: closing only. A write a drive ends by itself, aborted without
    // our cancel, is a failure like the others: tried again in 60 s)
    if (cancelled())
        return Outcome::Cancelled;
    // (the folder went while it was written to: a stick pulled out). A path
    // not found while the folder is there is a failure of its file (a path
    // too long for the drive), never «the folder isn't there»
    const bool folderGone = m_root.isEmpty() || m_lookup.isFolder(m_root) == false;
    if (folderGone || (error.kind == QLatin1String("gone") && error.code != kPathNotFound))
    {
        result->state = QStringLiteral("waiting");
        result->reason = QStringLiteral("notMounted");
        return Outcome::Blocked;
    }
    result->state = QStringLiteral("failing");
    result->error = error;
    return Outcome::Blocked;
}

bool BackupWorker::findFolder(BackupEvent *result)
{
    touch();
    const ShowBackup::Destination where = ShowBackup::resolveDestination(m_config.recorded, m_lookup);
    if (where.path.isEmpty())
    {
        result->state = QStringLiteral("waiting");
        result->reason = where.reason;
        result->label = where.label;
        return false;
    }
    // (a network path: its first access may take its time, here)
    if (m_lookup.isFolder(where.path) == false)
    {
        result->state = QStringLiteral("waiting");
        result->reason = QStringLiteral("folderMissing");
        return false;
    }
    if (where.volume.isEmpty() == false && where.volume != m_config.recorded.volume)
    {
        // (a stick formatted again: found by its label, its identity now)
        m_config.recorded.volume = where.volume;
        BackupEvent found;
        found.kind = BackupEvent::VolumeFound;
        found.volume.guid = where.volume;
        found.folder = nativePath(where.path);
        m_shared->post(found);
    }
    m_root = cleanPath(where.path);
    m_fileSystem = fileSystemOf(m_root);
    loadRecords();
    result->folder = nativePath(m_root);
    touch();
    return true;
}

bool BackupWorker::inside(const QString &show) const
{
    if (ShowBackup::relativeUnder(show, m_root).isEmpty() == false)
        return true;
    // (by their real paths too: another letter, a link)
    const QString folder = QFileInfo(parentOf(show)).canonicalFilePath();
    const QString root = QFileInfo(m_root).canonicalFilePath();
    if (folder.isEmpty() || root.isEmpty())
        return false;
    return pathKey(folder) == pathKey(root) || ShowBackup::relativeUnder(folder, root).isEmpty() == false;
}

bool BackupWorker::readShow(const BackupJob &job, QByteArray *bytes, FileError *error) const
{
    // (the spool: the bytes of a Save that may not be on the disk)
    const QString path = job.spool.isEmpty() == false && QFileInfo::exists(job.spool) ? job.spool : job.show;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) == false)
    {
        *error = fileError(QStringLiteral("readShow"), file.errorString(), job.show);
        return false;
    }
    *bytes = file.readAll();
    if (bytes->isEmpty())
    {
        *error = fileError(QStringLiteral("readShow"), file.errorString(), job.show);
        return false;
    }
    return true;
}

Outcome BackupWorker::copy(BackupJob &job, bool showOnly, BackupEvent *result)
{
    if (findFolder(result) == false)
        return Outcome::Blocked;
    // (a show that lives in the second folder: its copy would be itself)
    if (inside(job.show))
        return Outcome::Inside;

    const QString folderName = ShowBackup::showFolderName(job.show);
    const QString target = joinPath(m_root, folderName);
    FileError error;
    if (makeFolder(target, &error) == false)
        return failure(error, result);

    if (job.showDone == false)
    {
        QByteArray bytes = job.bytes;
        if (bytes.isEmpty() && readShow(job, &bytes, &error) == false)
        {
            if (QFileInfo::exists(job.show) == false)
                return Outcome::Dropped;
            result->state = QStringLiteral("failing");
            result->error = error;
            return Outcome::Blocked;
        }
        const QString final = joinPath(target, fileNameOf(job.show));
        const WriteResult written = writeFile(final, &bytes, QString(), true, -1, job.show);
        if (written.cancelled)
            return Outcome::Cancelled;
        if (written.ok == false)
            return failure(written.error, result);
        job.showDone = true;
        if (QAtomicInt *counter = s_showCounter.load())
            counter->ref();
        BackupEvent copied;
        copied.kind = BackupEvent::ShowCopied;
        copied.serial = m_eventSerial;
        copied.background = m_eventBackground;
        copied.show = job.show;
        copied.destination = nativePath(final);
        copied.folder = nativePath(m_root);
        copied.saveFailed = job.saveFailed;
        m_shared->post(copied);
        result->destination = copied.destination;
    }

    const bool media = m_config.media && job.companions.isEmpty() == false;
    if (showOnly)
        return media ? Outcome::Partial : Outcome::Done;
    if (media == false)
        return Outcome::Done;
    // (in show mode only the show file: the media wait)
    if (mediaMustWait())
        return Outcome::Held;

    const QString folder = parentOf(job.show);
    int count = 0;
    // (w6fix) a file that can't go alone (too large for the drive, open in
    // another program, unreadable here): the others go, the copy then fails
    // with it (said, tried again); a full or gone drive stops them all
    FileError alone;
    int failedAlone = 0;
    for (const QString &source : std::as_const(job.companions))
    {
        if (cancelled())
            return Outcome::Cancelled;
        // (w6fix: show mode switched on meanwhile: the rest at its end)
        if (mediaMustWait())
            return Outcome::Held;
        const QString relative = ShowBackup::relativeUnder(source, folder);
        const QFileInfo from(source);
        if (relative.isEmpty() || from.isFile() == false)
            continue;
        // (its folders below the show's folder)
        const QStringList parts = relative.split(QLatin1Char('/'));
        QString path = target;
        for (int i = 0; i + 1 < parts.size(); i++)
        {
            path = joinPath(path, parts.at(i));
            if (makeFolder(path, &error) == false)
                return failure(error, result);
        }
        const QString final = joinPath(target, relative);
        const QFileInfo there(final);
        // only when missing or different. (w6fix) What this computer copied
        // there last says it: the file here as it was then (its size, its
        // time), the copy as it was then (its size; its time, which FAT reads
        // shifted after a change of summer time). Not known: the file here
        // and the copy, 2 s apart at most (FAT keeps 2 s)
        if (there.isFile() && there.size() == from.size())
        {
            const QString key = recordKey(final);
            Record record = m_records.value(key);
            const bool known = record.size >= 0 && record.source != 0;
            const bool same = known ? record.size == from.size() && qAbs(record.source - modifiedMs(from)) <= kTimeSlackMs &&
                                          sameTime(record.modified, modifiedMs(there), m_fileSystem)
                                    : sameTime(modifiedMs(there), modifiedMs(from), m_fileSystem);
            if (same)
            {
                // (recorded as it reads now: a time shifted once is the same
                // next time)
                if (known == false || record.modified != modifiedMs(there))
                {
                    record.size = there.size();
                    record.modified = modifiedMs(there);
                    record.source = modifiedMs(from);
                    m_records.insert(key, record);
                    saveRecords();
                }
                continue;
            }
        }
        const WriteResult written = writeFile(final, nullptr, source, false, modifiedMs(from), job.show);
        if (written.cancelled)
            return Outcome::Cancelled;
        if (written.held)
            return Outcome::Held;
        if (written.ok == false)
        {
            if (failsAlone(written.error) && m_lookup.isFolder(m_root))
            {
                if (failedAlone == 0)
                    alone = written.error;
                failedAlone++;
                continue;
            }
            return failure(written.error, result);
        }
        count++;
        if (QAtomicInt *counter = s_mediaCounter.load())
            counter->ref();
    }
    result->media = count;
    if (failedAlone > 0)
    {
        // (the others are there; it is said, kept, tried again)
        result->state = QStringLiteral("failing");
        result->error = alone;
        return Outcome::Blocked;
    }
    return Outcome::Done;
}

QString BackupWorker::recordKey(const QString &final) const
{
    return pathKey(ShowBackup::relativeUnder(final, m_root));
}

void BackupWorker::promote(const QString &final, bool isShow)
{
    if (QFileInfo::exists(final))
        return;
    const QString key = recordKey(final);
    Record record = m_records.value(key);
    struct Candidate
    {
        QString path;
        qint64 modified = 0;
        bool part = false;
    };
    QList<Candidate> complete;
    for (const bool part : { false, true })
    {
        const QString path = final + (part ? QStringLiteral(".dtcpart") : QStringLiteral(".dtcold"));
        const QFileInfo info(path);
        if (info.isFile() == false)
            continue;
        const qint64 wanted = part ? record.partSize : record.size;
        bool whole = wanted >= 0 && info.size() == wanted;
        if (whole == false && isShow)
            whole = endsWithWorkspace(path);
        if (whole)
            complete.append({ path, modifiedMs(info), part });
    }
    if (complete.isEmpty())
        return;
    std::sort(complete.begin(), complete.end(), [](const Candidate &a, const Candidate &b) {
        return a.modified > b.modified;
    });
    // the newest whole copy back in its place (never deleted)
    const Candidate best = complete.first();
    if (moveFile(best.path, final, false, nullptr) == false)
        return;
    const QFileInfo info(final);
    record.size = info.size();
    record.modified = modifiedMs(info);
    record.sha1 = best.part ? record.partSha1 : record.sha1;
    // (a newer copy put back: the file here it came from isn't known)
    if (best.part)
        record.source = 0;
    // (a show file: what it holds now, whichever of them it was)
    if (isShow)
    {
        QFile file(final);
        if (file.open(QIODevice::ReadOnly))
            record.sha1 = sha1Of(file.readAll());
    }
    record.partSize = -1;
    record.partSha1.clear();
    m_records.insert(key, record);
    saveRecords();
    BackupEvent restored;
    restored.kind = BackupEvent::Restored;
    restored.file = fileNameOf(final);
    m_shared->post(restored);
}

void BackupWorker::testDelay()
{
    const int delay = s_delayMs;
    if (delay <= 0)
        return;
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < delay)
    {
        if (cancelled() && s_delayIgnoresCancel == false)
            return;
        QThread::msleep(10);
    }
}

void BackupWorker::slowChunk()
{
    const int delay = s_chunkDelayMs;
    if (delay <= 0)
        return;
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < delay && cancelled() == false)
    {
        touch();
        QThread::msleep(ulong(qBound(qint64(1), delay - clock.elapsed(), qint64(10))));
    }
}

void BackupWorker::pause(qint64 ms, bool media)
{
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < ms && cancelled() == false)
    {
        touch();
        if (media)
            serviceShows();
        QThread::msleep(ulong(qBound(qint64(1), ms - clock.elapsed(), qint64(20))));
    }
}

WriteResult BackupWorker::writeFile(const QString &final, const QByteArray *bytes, const QString &source, bool isShow,
                                    qint64 modified, const QString &show)
{
    WriteResult out;
    const QString name = fileNameOf(final);
    const QString key = recordKey(final);
    const bool fat = isFat(m_fileSystem);
    const QByteArray sha1 = bytes != nullptr ? sha1Of(*bytes) : QByteArray();
    QFile input;
    qint64 size = 0;
    if (bytes != nullptr)
    {
        size = bytes->size();
    }
    else
    {
        input.setFileName(source);
        if (input.open(QIODevice::ReadOnly) == false)
        {
            // (w6fix: of this file alone, not of the drive)
            out.error = fileError(QStringLiteral("readSource"), input.errorString(), source);
            return out;
        }
        size = input.size();
    }
    // (w6fix) FAT32 keeps files of 4 GB at most (exFAT any): refused before
    // anything there is touched, the next file goes
    if (isOldFat(m_fileSystem) && size > kFatLimit)
    {
        out.error = fileError(QStringLiteral("tooLarge"), QString(), final);
        return out;
    }

    // a stick pulled out while a file was put in place: the newest whole
    // copy back first
    promote(final, isShow);

    // what is there: this computer's last copy, or a change of another one
    // (the backup laptop saved there): that one is renamed aside, never
    // written over
    Record record = m_records.value(key);
    const QFileInfo there(final);
    if (there.exists())
    {
        bool ours = false;
        if (isShow)
        {
            QFile file(final);
            if (file.open(QIODevice::ReadOnly) == false)
            {
                out.error = fileError(QStringLiteral("other"), file.errorString(), final);
                return out;
            }
            const QByteArray hash = sha1Of(file.readAll());
            file.close();
            if (hash == sha1)
            {
                // (the same show is there already: nothing to write)
                record.size = there.size();
                record.modified = modifiedMs(there);
                record.sha1 = hash;
                m_records.insert(key, record);
                saveRecords();
                out.ok = true;
                return out;
            }
            // (w6fix: its bytes say it, whatever time a FAT drive reads for
            // it after a change of summer time)
            ours = record.size >= 0 && record.size == there.size() && record.sha1 == hash;
        }
        else
        {
            ours = record.size >= 0 && record.size == there.size() &&
                   sameTime(record.modified, modifiedMs(there), m_fileSystem);
        }
        if (ours == false)
        {
            const QString aside = ShowBackup::asideName(final, there.lastModified(), m_config.asideWords,
                                                        [](const QString &path) { return QFileInfo::exists(path); });
            FileError error;
            if (moveFile(final, aside, false, &error) == false)
            {
                out.error = error;
                return out;
            }
            m_records.remove(key);
            record = Record();
            BackupEvent foreign;
            foreign.kind = BackupEvent::Foreign;
            foreign.serial = m_eventSerial;
            foreign.background = m_eventBackground;
            foreign.show = show;
            foreign.file = name;
            foreign.aside = fileNameOf(aside);
            foreign.destination = nativePath(aside);
            m_shared->post(foreign);
        }
    }

    // into <name>.dtcpart, whole and on the device, then in its place
    const QString part = final + QStringLiteral(".dtcpart");
    if (QFileInfo::exists(part))
        removeFile(part);
    record.partSize = size;
    record.partSha1 = sha1;
    m_records.insert(key, record);
    saveRecords();

    testDelay();
    if (cancelled())
    {
        out.cancelled = true;
        return out;
    }

    OutFile file;
    if (file.open(part, &out.error) == false)
    {
        out.error.file = name;
        return out;
    }
    touch();
    qint64 failAfter = s_failAfter;
    QString failKind;
    {
        // (a test: how it fails, for which file)
        QMutexLocker locker(&testVolumesMutex());
        failKind = testFailKind();
        if (testFailFile().isEmpty() == false && testFailFile().compare(name, Qt::CaseInsensitive) != 0)
            failAfter = -1;
    }
    QElapsedTimer clock;
    clock.start();
    qint64 written = 0;
    QByteArray chunk;
    while (written < size)
    {
        if (cancelled())
        {
            file.abandon(true);
            out.cancelled = true;
            return out;
        }
        if (isShow == false)
        {
            // (w6fix) a Save meanwhile: its show file first, whatever the
            // speed of the drive (one slower than the rate of the media
            // never pauses)
            serviceShows();
            if (cancelled())
            {
                file.abandon(true);
                out.cancelled = true;
                return out;
            }
            // (w6fix) show mode switched on: this file and the rest wait for
            // its end; the copy there stays as it was
            if (mediaMustWait())
            {
                file.abandon(true);
                out.held = true;
                return out;
            }
        }
        const char *data = nullptr;
        qint64 length = qMin(kChunk, size - written);
        if (bytes != nullptr)
        {
            data = bytes->constData() + written;
        }
        else
        {
            chunk = input.read(length);
            if (chunk.size() != length)
            {
                file.abandon(true);
                out.error = fileError(QStringLiteral("readSource"), input.errorString(), source);
                return out;
            }
            data = chunk.constData();
        }
        // (a test: the device full after so many bytes, or what it says)
        if (failAfter >= 0 && written + length > failAfter)
        {
            const qint64 left = qMax<qint64>(0, failAfter - written);
            FileError ignored;
            if (left > 0)
                file.write(data, left, &ignored);
            file.abandon(s_failLeavesPart == false);
            out.error = fileError(failKind, QStringLiteral("(test) the write failed"), final);
            out.error.code = s_failCode;
            return out;
        }
        if (file.write(data, length, &out.error) == false)
        {
            file.abandon(true);
            out.error.file = name;
            return out;
        }
        written += length;
        if (isShow == false)
            slowChunk();
        touch();
        if (steadyMs() - m_lastProgressEvent >= 200 && size > 0)
        {
            m_lastProgressEvent = steadyMs();
            BackupEvent progress;
            progress.kind = BackupEvent::Progress;
            progress.serial = m_eventSerial;
            progress.background = m_eventBackground;
            progress.show = show;
            progress.file = name;
            progress.progress = qreal(written) / qreal(size);
            m_shared->post(progress);
        }
        // (the media at most 4 MB/s; a Save meanwhile: its show file first)
        if (isShow == false)
        {
            const qint64 due = written * 1000 / kMediaBytesPerSecond;
            pause(due - clock.elapsed(), true);
        }
    }
    if (modified >= 0)
        file.setModified(modified);
    if (file.finish(&out.error) == false)
    {
        removeFile(part);
        out.error.file = name;
        return out;
    }
    if (cancelled())
    {
        removeFile(part);
        out.cancelled = true;
        return out;
    }
    if (putInPlace(part, final, fat, &out.error) == false)
    {
        removeFile(part);
        out.error.file = name;
        return out;
    }
    const QFileInfo done(final);
    record.size = done.size();
    record.modified = modifiedMs(done);
    record.sha1 = sha1;
    record.source = isShow ? 0 : modified;
    record.partSize = -1;
    record.partSha1.clear();
    m_records.insert(key, record);
    saveRecords();
    touch();
    out.ok = true;
    return out;
}

bool BackupWorker::putInPlace(const QString &part, const QString &final, bool fat, FileError *error)
{
    if (fat == false)
        return moveFile(part, final, true, error);
    // FAT, exFAT: no atomic replace. The old one aside, the new one in its
    // place, the old one gone: a stick pulled out leaves one of them whole
    const QString old = final + QStringLiteral(".dtcold");
    const bool hadOne = QFileInfo::exists(final);
    if (hadOne)
    {
        if (QFileInfo::exists(old))
            removeFile(old);
        if (moveFile(final, old, false, error) == false)
            return false;
    }
    if (moveFile(part, final, false, error) == false)
    {
        if (hadOne)
            moveFile(old, final, false, nullptr);
        return false;
    }
    if (hadOne)
        removeFile(old);
    return true;
}

void BackupWorker::serviceShows()
{
    if (m_servicing || cancelled())
        return;
    for (;;)
    {
        BackupJob job;
        {
            QMutexLocker locker(&m_shared->mutex);
            int index = -1;
            for (int i = 0; i < m_shared->jobs.size() && index < 0; i++)
            {
                const BackupJob &waiting = m_shared->jobs.at(i);
                if (waiting.serial != m_current && waiting.blocked == false && waiting.showDone == false)
                    index = i;
            }
            if (index < 0)
                return;
            job = m_shared->jobs.at(index);
        }
        const QString root = m_root;
        const QString fileSystem = m_fileSystem;
        const quint64 serial = m_eventSerial;
        const bool background = m_eventBackground;
        const QHash<QString, Record> records = m_records;
        const QString recordsKey = m_recordsKey;
        m_servicing = true;
        process(job, true);
        m_servicing = false;
        // (back to the media being copied, in the same folder, with what was
        // written there)
        m_root = root;
        m_fileSystem = fileSystem;
        m_eventSerial = serial;
        m_eventBackground = background;
        if (recordsKey != m_recordsKey)
        {
            m_records = records;
            m_recordsKey = recordsKey;
        }
        if (cancelled())
            return;
    }
}

void BackupWorker::spool(const BackupJob &job)
{
    if (m_config.appData.isEmpty() || cancelled())
        return;
    // (w6fix) a newer Save of the show owns its spool (the bytes of a Save
    // that failed may be only there): never written over by an older one.
    // Looked at and written under the lock: a Save adds its job under it
    // before it writes its own spool
    QMutexLocker locker(&m_shared->mutex);
    for (const BackupJob &other : std::as_const(m_shared->jobs))
    {
        if (other.key == job.key && other.serial > job.serial)
            return;
    }
    const QString base = spoolBaseOf(m_config.appData, job.key);
    QDir().mkpath(parentOf(base));
    if (job.showDone)
    {
        QFile::remove(base + QStringLiteral(".qxw"));
    }
    else if (job.bytes.isEmpty() == false)
    {
        QSaveFile file(base + QStringLiteral(".qxw"));
        if (file.open(QIODevice::WriteOnly) && file.write(job.bytes) == job.bytes.size())
            file.commit();
        else
            file.cancelWriting();
    }
    QJsonObject object;
    object.insert(QStringLiteral("show"), job.show);
    object.insert(QStringLiteral("companions"), QJsonArray::fromStringList(job.companions));
    object.insert(QStringLiteral("saveFailed"), job.saveFailed);
    object.insert(QStringLiteral("showDone"), job.showDone);
    QSaveFile file(base + QStringLiteral(".json"));
    if (file.open(QIODevice::WriteOnly))
    {
        file.write(QJsonDocument(object).toJson(QJsonDocument::Compact));
        file.commit();
    }
}

void BackupWorker::identify(const QString &folder)
{
    BackupEvent event;
    event.kind = BackupEvent::Identified;
    event.file = folder;
    event.identified = identifyFolder(folder, &event.volume, &event.relative, &event.network);
    QMutexLocker locker(&m_shared->mutex);
    // (w6fix: the copies that come next go by it at once; the GUI records it
    // in the settings when it hears it)
    if (event.identified && event.network == false && event.volume.guid.isEmpty() == false &&
        pathKey(m_shared->config.recorded.folder) == pathKey(folder))
    {
        m_shared->config.recorded.volume = event.volume.guid;
        m_shared->config.recorded.label = event.volume.label;
        m_shared->config.recorded.relative = event.relative;
    }
    m_shared->postLocked(event);
    m_shared->running = 0;
}

QString BackupWorker::destinationKey() const
{
    if (m_config.recorded.volume.isEmpty() == false)
        return m_config.recorded.volume.toCaseFolded() + QLatin1Char('|') + pathKey(m_config.recorded.relative);
    return pathKey(m_config.recorded.folder);
}

void BackupWorker::loadRecords()
{
    // (w6fix) per destination: back to a folder, to a stick (two sticks of
    // one label, the stick and the share of the backup laptop in turns),
    // its own records, never the other one's
    const QString key = destinationKey();
    if (m_recordsLoaded && key == m_recordsKey)
        return;
    m_records.clear();
    m_recordsKey = key;
    m_recordsLoaded = true;
    if (m_config.appData.isEmpty())
        return;
    if (m_destinationsLoaded == false)
    {
        m_destinationsLoaded = true;
        QFile file(m_config.appData + QStringLiteral("/backup/written.json"));
        if (file.open(QIODevice::ReadOnly))
        {
            const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
            m_destinations = object.value(QStringLiteral("destinations")).toObject();
            // (the first form: one folder's)
            if (object.contains(QStringLiteral("folder")))
                m_destinations.insert(object.value(QStringLiteral("folder")).toString(),
                                      QJsonObject({ { QStringLiteral("files"), object.value(QStringLiteral("files")) } }));
        }
    }
    QJsonObject entry = m_destinations.value(key).toObject();
    // (copied there before what it is on was known: the folder's)
    const QString folderKey = pathKey(m_config.recorded.folder);
    if (entry.isEmpty() && key != folderKey)
        entry = m_destinations.value(folderKey).toObject();
    const QJsonObject files = entry.value(QStringLiteral("files")).toObject();
    for (auto it = files.constBegin(); it != files.constEnd(); ++it)
    {
        const QJsonObject value = it.value().toObject();
        Record record;
        record.size = qint64(value.value(QStringLiteral("size")).toDouble(-1));
        record.modified = qint64(value.value(QStringLiteral("modified")).toDouble());
        record.sha1 = QByteArray::fromHex(value.value(QStringLiteral("sha1")).toString().toLatin1());
        record.source = qint64(value.value(QStringLiteral("source")).toDouble());
        record.partSize = qint64(value.value(QStringLiteral("partSize")).toDouble(-1));
        record.partSha1 = QByteArray::fromHex(value.value(QStringLiteral("partSha1")).toString().toLatin1());
        m_records.insert(it.key(), record);
    }
}

void BackupWorker::saveRecords()
{
    if (m_config.appData.isEmpty() || cancelled() || m_recordsLoaded == false)
        return;
    QJsonObject files;
    for (auto it = m_records.constBegin(); it != m_records.constEnd(); ++it)
    {
        QJsonObject entry;
        entry.insert(QStringLiteral("size"), double(it->size));
        entry.insert(QStringLiteral("modified"), double(it->modified));
        entry.insert(QStringLiteral("sha1"), QString::fromLatin1(it->sha1.toHex()));
        if (it->source != 0)
            entry.insert(QStringLiteral("source"), double(it->source));
        if (it->partSize >= 0)
        {
            entry.insert(QStringLiteral("partSize"), double(it->partSize));
            entry.insert(QStringLiteral("partSha1"), QString::fromLatin1(it->partSha1.toHex()));
        }
        files.insert(it.key(), entry);
    }
    m_destinations.insert(m_recordsKey, QJsonObject({ { QStringLiteral("used"), double(QDateTime::currentMSecsSinceEpoch()) },
                                                      { QStringLiteral("files"), files } }));
    // (the ones used last; one forgotten only costs a copy kept aside once)
    while (m_destinations.size() > kRecordedDestinations)
    {
        QString oldest;
        double oldestUsed = 0;
        for (auto it = m_destinations.constBegin(); it != m_destinations.constEnd(); ++it)
        {
            const double used = it.value().toObject().value(QStringLiteral("used")).toDouble();
            if (it.key() != m_recordsKey && (oldest.isEmpty() || used < oldestUsed))
            {
                oldest = it.key();
                oldestUsed = used;
            }
        }
        if (oldest.isEmpty())
            break;
        m_destinations.remove(oldest);
    }
    QJsonObject object;
    object.insert(QStringLiteral("destinations"), m_destinations);
    QDir().mkpath(m_config.appData + QStringLiteral("/backup"));
    QSaveFile file(m_config.appData + QStringLiteral("/backup/written.json"));
    if (file.open(QIODevice::WriteOnly))
    {
        file.write(QJsonDocument(object).toJson(QJsonDocument::Compact));
        file.commit();
    }
}

} // namespace

/*********************************************************************
 * The pure parts
 *********************************************************************/

ShowBackup::Destination ShowBackup::resolveDestination(const Recorded &recorded, const VolumeLookup &lookup)
{
    Destination destination;
    if (recorded.folder.isEmpty())
    {
        destination.reason = QStringLiteral("noFolder");
        return destination;
    }
    // a network path (or one whose volume isn't known): as it is, never a
    // look at the volumes
    if (recorded.volume.isEmpty())
    {
        destination.path = cleanPath(recorded.folder);
        return destination;
    }
    // its volume where it is now (the stick that was E: and is F:)
    const QStringList mounts = lookup.mountPoints ? lookup.mountPoints(recorded.volume) : QStringList();
    if (mounts.isEmpty() == false)
    {
        const QString path = joinPath(mounts.first(), recorded.relative);
        if (lookup.isFolder && lookup.isFolder(path) == false)
        {
            destination.reason = QStringLiteral("folderMissing");
            return destination;
        }
        destination.path = path;
        return destination;
    }
    // not there: a volume of its label on which the folder is (a stick
    // formatted again), never one without it
    QString sameLabel;
    if (recorded.label.isEmpty() == false && lookup.volumes)
    {
        for (const Volume &volume : lookup.volumes())
        {
            if (volume.root.isEmpty() || volume.label.compare(recorded.label, Qt::CaseInsensitive) != 0)
                continue;
            const QString path = joinPath(volume.root, recorded.relative);
            if (lookup.isFolder && lookup.isFolder(path))
            {
                destination.path = path;
                destination.volume = volume.guid;
                return destination;
            }
            sameLabel = volume.label;
        }
    }
    if (sameLabel.isEmpty() == false)
    {
        destination.reason = QStringLiteral("chooseAgain");
        destination.label = sameLabel;
        return destination;
    }
    destination.reason = QStringLiteral("notMounted");
    return destination;
}

QString ShowBackup::relativeUnder(const QString &path, const QString &folder)
{
    const QString file = cleanPath(path);
    QString root = cleanPath(folder);
    if (file.isEmpty() || root.isEmpty())
        return QString();
    if (root.endsWith(QLatin1Char('/')) == false)
        root += QLatin1Char('/');
#if defined(Q_OS_WIN)
    const Qt::CaseSensitivity cs = Qt::CaseInsensitive;
#else
    const Qt::CaseSensitivity cs = Qt::CaseSensitive;
#endif
    if (file.size() <= root.size() || file.startsWith(root, cs) == false)
        return QString();
    const QString relative = file.mid(root.size());
    // (one that climbs out of it is not below it)
    for (const QString &part : relative.split(QLatin1Char('/')))
    {
        if (part == QLatin1String("..") || part.isEmpty())
            return QString();
    }
    return relative;
}

QString ShowBackup::showFolderName(const QString &show)
{
    const QString folder = parentOf(show);
    const QString name = folder.mid(folder.lastIndexOf(QLatin1Char('/')) + 1);
    if (name.isEmpty() || name.endsWith(QLatin1Char(':')))
        return QString::fromLatin1(kRootFolderName);
    return name;
}

QString ShowBackup::asideName(const QString &file, const QDateTime &time, const QString &words,
                              const std::function<bool(const QString &)> &taken)
{
    const QString clean = cleanPath(file);
    const int slash = int(clean.lastIndexOf(QLatin1Char('/')));
    const QString folder = clean.left(slash + 1);
    const QString name = clean.mid(slash + 1);
    const int dot = int(name.lastIndexOf(QLatin1Char('.')));
    QString base = dot > 0 ? name.left(dot) : name;
    const QString extension = dot > 0 ? name.mid(dot) : QString();
    const QString stamp = (time.isValid() ? time : QDateTime::currentDateTime()).toString(QStringLiteral("yyyy-MM-dd HH.mm"));
    const QString added = QStringLiteral(" (") + words + QLatin1Char(' ') + stamp + QLatin1Char(')');
    // (w6fix: a name of a drive keeps 255 characters at most: a long one
    // loses the end of its own name, never its extension nor the words)
    const int room = 240 - int(added.size() + extension.size());
    if (base.size() > room)
        base = base.left(qMax(1, room)).trimmed();
    const QString aside = folder + base + added;
    QString proposed = aside + extension;
    for (int n = 2; taken && taken(proposed) && n < 1000; n++)
        proposed = aside + QStringLiteral(" (") + QString::number(n) + QLatin1Char(')') + extension;
    return proposed;
}

/*********************************************************************
 * Tests
 *********************************************************************/

void ShowBackup::setVolumesForTest(const QList<Volume> &volumes)
{
    QMutexLocker locker(&testVolumesMutex());
    testVolumes() = volumes;
    s_volumesInjected = true;
}

void ShowBackup::setDelayForTest(int ms, bool ignoresCancel)
{
    s_delayMs = ms;
    s_delayIgnoresCancel = ignoresCancel;
}

void ShowBackup::setFailAfterBytesForTest(qint64 bytes, bool leavesPart)
{
    s_failAfter = bytes;
    s_failLeavesPart = leavesPart;
}

void ShowBackup::setFailKindForTest(const QString &kind, quint32 code, const QString &onlyFile)
{
    QMutexLocker locker(&testVolumesMutex());
    testFailKind() = kind.isEmpty() ? QStringLiteral("full") : kind;
    testFailFile() = onlyFile;
    s_failCode = code;
}

void ShowBackup::setChunkDelayForTest(int ms)
{
    s_chunkDelayMs = ms;
}

bool ShowBackup::makeLargeFileForTest(const QString &path, qint64 size)
{
#if defined(Q_OS_WIN)
    HANDLE handle = CreateFileW(wide(path).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        return false;
    DWORD returned = 0;
    LARGE_INTEGER end;
    end.QuadPart = size;
    const bool ok = DeviceIoControl(handle, FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &returned, nullptr) != FALSE &&
                    SetFilePointerEx(handle, end, nullptr, FILE_BEGIN) != FALSE && SetEndOfFile(handle) != FALSE;
    CloseHandle(handle);
    return ok;
#else
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.resize(size);
#endif
}

void ShowBackup::setCopyCounterForTest(QAtomicInt *shows, QAtomicInt *media)
{
    s_showCounter = shows;
    s_mediaCounter = media;
}

void ShowBackup::setTimingForTest(int retryMs, int notRespondingMs)
{
    s_retryMs = retryMs;
    s_notRespondingMs = notRespondingMs;
}

void ShowBackup::resetTestHooks()
{
    {
        QMutexLocker locker(&testVolumesMutex());
        testVolumes().clear();
        testFailKind() = QStringLiteral("full");
        testFailFile().clear();
    }
    // (still injected: an empty table, never this computer's volumes)
    s_delayMs = 0;
    s_delayIgnoresCancel = false;
    s_failAfter = -1;
    s_failLeavesPart = false;
    s_failCode = 0;
    s_chunkDelayMs = 0;
    s_showCounter = nullptr;
    s_mediaCounter = nullptr;
    s_retryMs = 60000;
    s_notRespondingMs = 20000;
}

int ShowBackup::liveWorkersForTest()
{
    return s_liveWorkers;
}

int ShowBackup::systemVolumeCallsForTest()
{
    return s_systemCalls;
}

bool ShowBackup::waitForIdleForTest(int ms)
{
    QElapsedTimer clock;
    clock.start();
    for (;;)
    {
        QCoreApplication::sendPostedEvents(this);
        bool idle = true;
        {
            QMutexLocker locker(&m_shared->mutex);
            for (const BackupJob &job : std::as_const(m_shared->jobs))
                idle = idle && (job.blocked || (job.mediaHeld && m_shared->config.showMode && m_shared->mediaNow == false));
            idle = idle && m_shared->running == 0 && m_shared->identify.isEmpty() && m_shared->retry == false;
        }
        if (idle)
        {
            QCoreApplication::sendPostedEvents(this);
            return true;
        }
        if (clock.elapsed() > ms)
            return false;
        QThread::msleep(5);
    }
}

/*********************************************************************
 * The GUI side
 *********************************************************************/

ShowBackup::ShowBackup(AppSettings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_shared(std::make_shared<BackupShared>())
{
    m_shared->receiver = this;
    // (w7: its records and spool in the data folder, or a test copy's own)
    m_appData = DtcPaths::dataFolder();

    // a copy that runs: «la carpeta no responde» after 20 s without moving
    m_watch = new QTimer(this);
    m_watch->setInterval(1000);
    connect(m_watch, &QTimer::timeout, this, &ShowBackup::slotWatch);
    // several messages for one volume that arrives (its interface, its
    // volume): one retry
    m_arrival = new QTimer(this);
    m_arrival->setSingleShot(true);
    m_arrival->setInterval(500);
    connect(m_arrival, &QTimer::timeout, this, [this]() { poke(); });

    if (m_settings != nullptr)
    {
        connect(m_settings, &AppSettings::backupChanged, this, &ShowBackup::slotSettingsChanged);
        connect(m_settings, &AppSettings::liveSafetyChanged, this, &ShowBackup::slotSettingsChanged);
        m_showMode = m_settings->showMode();
    }
    pushConfig();
    // the copies the last session didn't finish (the worker starts only
    // when there are some, or when a Save comes)
    restorePending();
}

ShowBackup::~ShowBackup()
{
    shutdown(3000);
}

bool ShowBackup::active() const
{
    return m_settings != nullptr && m_settings->backupEnabled() && m_settings->backupFolder().isEmpty() == false;
}

void ShowBackup::startWorker()
{
    if (m_thread != nullptr || m_accepting == false)
        return;
    const std::shared_ptr<BackupShared> shared = m_shared;
    m_thread = QThread::create([shared]() {
        BackupWorker worker(shared);
        worker.run();
    });
    m_thread->setObjectName(QStringLiteral("dtc-backup"));
    m_thread->start();
}

void ShowBackup::pushConfig()
{
    BackupConfig config;
    if (m_settings != nullptr)
    {
        config.recorded.folder = cleanPath(m_settings->backupFolder());
        config.recorded.volume = m_settings->backupVolume();
        config.recorded.label = m_settings->backupLabel();
        config.recorded.relative = m_settings->backupRelative();
        config.media = m_settings->backupMedia();
        config.showMode = m_settings->showMode();
    }
    config.appData = m_appData;
    config.asideWords = tr("changed on another computer");
    QMutexLocker locker(&m_shared->mutex);
    // (w6fix) the identity the worker found itself, until the settings
    // have it (its answer comes after)
    if (config.recorded.volume.isEmpty() && pathKey(config.recorded.folder) == pathKey(m_shared->config.recorded.folder) &&
        m_identifyAsked.isEmpty() == false)
    {
        config.recorded.volume = m_shared->config.recorded.volume;
        config.recorded.label = m_shared->config.recorded.label;
        config.recorded.relative = m_shared->config.recorded.relative;
    }
    m_shared->config = config;
    m_shared->showMode = config.showMode;
    m_shared->wake.wakeAll();
}

void ShowBackup::poke(bool mediaNow)
{
    if (m_jobs.isEmpty() || active() == false)
        return;
    startWorker();
    QMutexLocker locker(&m_shared->mutex);
    m_shared->retry = true;
    if (mediaNow)
        m_shared->mediaNow = true;
    m_shared->wake.wakeAll();
}

void ShowBackup::slotSettingsChanged()
{
    const bool showMode = m_settings->showMode();
    const bool showModeEnded = m_showMode && showMode == false;
    // (w6fix: a «Copiar ahora» of before is not for the show that starts:
    // its media stop with the others)
    if (m_showMode == false && showMode)
        m_shared->mediaNow = false;
    m_showMode = showMode;
    pushConfig();
    if (active() == false)
    {
        m_asideFiles.clear();
        m_asideNames.clear();
        // switched off: no copy waits any more (the shows are in their files)
        if (m_jobs.isEmpty() == false)
        {
            {
                QMutexLocker locker(&m_shared->mutex);
                m_shared->jobs.clear();
            }
            for (const JobInfo &info : std::as_const(m_jobs))
                removeSpool(info.show, true);
            m_jobs.clear();
            m_settings->setBackupPending(QStringList());
            qCInfo(lcDtc).noquote() << "second copy: switched off, the copies not done are forgotten";
        }
        m_blockedSince = -1;
        emit changed();
        return;
    }
    // (a folder whose volume isn't known yet: the worker looks at it)
    const QString folder = cleanPath(m_settings->backupFolder());
    if (m_settings->backupVolume().isEmpty() && pathKey(folder) != m_identifyAsked)
    {
        m_identifyAsked = pathKey(folder);
        startWorker();
        QMutexLocker locker(&m_shared->mutex);
        m_shared->identify = folder;
        m_shared->wake.wakeAll();
    }
    if (m_thread == nullptr && m_jobs.isEmpty() == false)
        startWorker();
    // (the end of show mode: the media that waited)
    if (showModeEnded)
        poke();
    emit changed();
}

void ShowBackup::restorePending()
{
    if (m_settings == nullptr || active() == false)
        return;
    const QStringList pending = m_settings->backupPending();
    if (pending.isEmpty())
        return;
    QList<BackupJob> jobs;
    for (const QString &show : pending)
    {
        BackupJob job;
        job.show = cleanPath(show);
        job.key = pathKey(job.show);
        if (job.show.isEmpty() || m_jobs.contains(job.key))
            continue;
        const QString base = spoolBaseOf(m_appData, job.key);
        if (QFileInfo::exists(base + QStringLiteral(".qxw")))
            job.spool = base + QStringLiteral(".qxw");
        QFile file(base + QStringLiteral(".json"));
        if (file.open(QIODevice::ReadOnly))
        {
            const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
            for (const QJsonValue &companion : object.value(QStringLiteral("companions")).toArray())
                job.companions.append(companion.toString());
            job.saveFailed = object.value(QStringLiteral("saveFailed")).toBool();
        }
        // (its show file again too: a later Save may not have reached the
        // second folder; the same bytes there are not written again)
        JobInfo info;
        info.show = job.show;
        info.saveFailed = job.saveFailed;
        // (said when it is done: «Copia hecha en …»; no message meanwhile)
        info.wasBlocked = true;
        info.quiet = true;
        m_jobs.insert(job.key, info);
        jobs.append(job);
    }
    {
        QMutexLocker locker(&m_shared->mutex);
        for (BackupJob &job : jobs)
        {
            job.serial = m_shared->nextSerial++;
            m_jobs[job.key].serial = job.serial;
            m_shared->jobs.append(job);
        }
        m_shared->wake.wakeAll();
    }
    qCInfo(lcDtc).noquote() << QStringLiteral("second copy: %1 copy(ies) of the last session not done, tried again")
                               .arg(jobs.size());
    startWorker();
}

void ShowBackup::addPending(const QString &show)
{
    QStringList pending = m_settings->backupPending();
    for (const QString &path : pending)
    {
        if (pathKey(path) == pathKey(show))
            return;
    }
    pending.append(show);
    m_settings->setBackupPending(pending);
}

void ShowBackup::removePending(const QString &show)
{
    QStringList pending = m_settings->backupPending();
    const int before = int(pending.size());
    pending.erase(std::remove_if(pending.begin(), pending.end(),
                                 [&show](const QString &path) { return pathKey(path) == pathKey(show); }),
                  pending.end());
    if (pending.size() != before)
        m_settings->setBackupPending(pending);
}

QString ShowBackup::spoolFile(const QString &show, const QString &suffix) const
{
    return spoolBaseOf(m_appData, pathKey(show)) + suffix;
}

void ShowBackup::writeSpool(const QString &show, const QByteArray &bytes, const QStringList &companions, bool saveFailed)
{
    if (m_appData.isEmpty())
        return;
    QDir().mkpath(parentOf(spoolFile(show, QString())));
    // (its bytes: a Save that failed, they may be nowhere else; one that
    // wrote them: the show file has them, an older spool goes)
    if (saveFailed)
    {
        QSaveFile file(spoolFile(show, QStringLiteral(".qxw")));
        if (file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size())
            file.commit();
        else
            file.cancelWriting();
    }
    else
    {
        QFile::remove(spoolFile(show, QStringLiteral(".qxw")));
    }
    // (w6fix: for the next start, its files and whether it failed: never
    // what an older Save of the show said)
    QJsonObject object;
    object.insert(QStringLiteral("show"), show);
    object.insert(QStringLiteral("companions"), QJsonArray::fromStringList(companions));
    object.insert(QStringLiteral("saveFailed"), saveFailed);
    object.insert(QStringLiteral("showDone"), false);
    QSaveFile json(spoolFile(show, QStringLiteral(".json")));
    if (json.open(QIODevice::WriteOnly))
    {
        json.write(QJsonDocument(object).toJson(QJsonDocument::Compact));
        json.commit();
    }
}

void ShowBackup::removeSpool(const QString &show, bool all)
{
    if (m_appData.isEmpty())
        return;
    QFile::remove(spoolFile(show, QStringLiteral(".qxw")));
    if (all)
        QFile::remove(spoolFile(show, QStringLiteral(".json")));
}

QString ShowBackup::chooseFolder(const QUrl &url)
{
    const QString folder = cleanPath(url.isLocalFile() ? url.toLocalFile() : url.toString());
    if (folder.isEmpty() || m_settings == nullptr)
        return tr("Choose a folder");
    // (strings only: the GUI never looks at the second folder)
    if (m_currentShow.isEmpty() == false)
    {
        const QString showFolder = parentOf(m_currentShow);
        if (pathKey(folder) == pathKey(showFolder) || relativeUnder(folder, showFolder).isEmpty() == false)
            return tr("That is the folder of the show open (or one inside it): choose a folder on another drive");
    }
    if (ShowVersions::isFolderName(fileNameOf(folder)))
        return tr("That is a folder of previous versions: choose another one");
    m_inside.clear();
    m_folderNow.clear();
    m_reason.clear();
    m_error.clear();
    m_asideFiles.clear();
    m_asideNames.clear();
    // (first: the settings that change ask the worker about it at once)
    m_identifyAsked.clear();
    if (pathKey(folder) != pathKey(m_settings->backupFolder()))
    {
        m_settings->setBackupFolder(folder);
        qCInfo(lcDtc).noquote() << "second copy: a folder was chosen";
    }
    else
    {
        // (w6fix) the same folder again: «this is the folder now». What it is
        // on is looked at again (a new stick at the letter of the one lost,
        // with the folder made on it: never «not there» for good)
        m_settings->setBackupIdentity(QString(), QString(), QString());
        if (active() && m_identifyAsked.isEmpty())
        {
            // (it had none: no setting changed, asked here; the worker forgets
            // what it found of it before)
            pushConfig();
            m_identifyAsked = pathKey(folder);
            startWorker();
            QMutexLocker locker(&m_shared->mutex);
            m_shared->identify = cleanPath(m_settings->backupFolder());
            m_shared->wake.wakeAll();
        }
        qCInfo(lcDtc).noquote() << "second copy: the same folder was chosen again: what it is on is looked at again";
    }
    // (the copies that wait go there now)
    poke();
    emit changed();
    return QString();
}

void ShowBackup::copyNow()
{
    if (active() == false)
        return;
    if (m_jobs.isEmpty() == false)
    {
        poke(true);
        return;
    }
    // nothing waits: the show open, from its file
    if (m_currentShow.isEmpty())
        return;
    const QString show = cleanPath(m_currentShow);
    // (w6fix: one that lives in the second folder: no copy, no job)
    if (insideSecondFolder(show))
    {
        emit changed();
        return;
    }
    const ShowFiles files = m_files ? m_files(m_currentShow) : ShowFiles();
    JobInfo &info = m_jobs[pathKey(show)];
    info.show = show;
    // (Options says how it goes: no message of a missing folder)
    info.quiet = true;
    addPending(show);
    {
        QMutexLocker locker(&m_shared->mutex);
        BackupJob job;
        job.serial = m_shared->nextSerial++;
        info.serial = job.serial;
        job.show = show;
        job.key = pathKey(show);
        job.companions = files.companions;
        m_shared->jobs.append(job);
        m_shared->mediaNow = true;
        m_shared->wake.wakeAll();
    }
    startWorker();
    emit changed();
}

void ShowBackup::enqueue(const QString &show, const QByteArray &bytes, const QStringList &companions, bool saveFailed)
{
    if (m_accepting == false || active() == false || bytes.isEmpty())
        return;
    const QString path = cleanPath(show);
    const QString key = pathKey(path);
    // (w6fix) a show that lives in the second folder: no copy, no job (no
    // message of a folder missing, nothing pending, nothing spooled: a Save
    // that failed there has its recovery copy)
    if (insideSecondFolder(path))
    {
        refreshOutsideFiles();
        emit changed();
        return;
    }
    JobInfo &info = m_jobs[key];
    info.show = path;
    info.saveFailed = saveFailed;
    info.showDone = false;
    info.held = false;
    info.quiet = false;
    // (kept until the copy is done, synced at once: a crash, a pulled plug)
    addPending(path);
    {
        QMutexLocker locker(&m_shared->mutex);
        // one copy per show: a new Save replaces the bytes of one not
        // started (never the one being made: its show file comes after)
        int index = -1;
        for (int i = 0; i < m_shared->jobs.size(); i++)
        {
            if (m_shared->jobs.at(i).key == key && m_shared->jobs.at(i).serial != m_shared->running)
                index = i;
        }
        BackupJob job;
        job.serial = m_shared->nextSerial++;
        job.show = path;
        job.key = key;
        job.bytes = bytes;
        job.companions = companions;
        job.saveFailed = saveFailed;
        info.serial = job.serial;
        if (index >= 0)
            m_shared->jobs[index] = job;
        else
            m_shared->jobs.append(job);
        // (a Save tries again the copies that wait)
        m_shared->retry = true;
        m_shared->wake.wakeAll();
    }
    // the bytes of a Save that failed may be nowhere else: spooled at once;
    // a Save that wrote them: the show file has them (a spool of an older
    // failed one goes). (w6fix) After its job is in the list: an older copy
    // of the show that ends meanwhile never writes over it
    writeSpool(path, bytes, companions, saveFailed);
    startWorker();
    refreshOutsideFiles();
    emit changed();
}

bool ShowBackup::nativeMessage(void *message)
{
#if defined(Q_OS_WIN)
    const MSG *msg = static_cast<const MSG *>(message);
    if (msg == nullptr || msg->message != WM_DEVICECHANGE)
        return false;
    int type = -1;
    if (msg->wParam == DBT_DEVICEARRIVAL && msg->lParam != 0)
        type = int(reinterpret_cast<const DEV_BROADCAST_HDR *>(msg->lParam)->dbch_devicetype);
    return deviceMessage(msg->message, quintptr(msg->wParam), type);
#else
    Q_UNUSED(message)
    return false;
#endif
}

bool ShowBackup::deviceMessage(unsigned message, quintptr wParam, int deviceType)
{
    // a volume that arrives (a stick, the share of a laptop mapped to a
    // letter); its device interface comes too: only the volume counts, and
    // several of them in 500 ms are one retry
    if (message != kWmDeviceChange || wParam != kDbtDeviceArrival || deviceType != kDbtDevTypVolume)
        return false;
    bool blocked = false;
    for (const JobInfo &info : std::as_const(m_jobs))
        blocked = blocked || info.blocked.isEmpty() == false;
    if (blocked == false || m_accepting == false)
        return false;
    m_arrival->start();
    return true;
}

bool ShowBackup::shutdown(int ms)
{
    m_accepting = false;
    m_watch->stop();
    m_arrival->stop();
    if (m_thread == nullptr)
    {
        QMutexLocker locker(&m_shared->mutex);
        m_shared->receiver = nullptr;
        return true;
    }
    QElapsedTimer clock;
    clock.start();
    // (a show file being written gets its moment: a Save just before
    // closing; no media)
    {
        QMutexLocker locker(&m_shared->mutex);
        m_shared->finishing = true;
        m_shared->wake.wakeAll();
    }
    m_thread->wait(QDeadlineTimer(qMin(ms / 2, 1500)));
    if (m_thread->isFinished() == false)
    {
        {
            QMutexLocker locker(&m_shared->mutex);
            m_shared->cancel = true;
            m_shared->wake.wakeAll();
        }
        // (a hung CreateFile/WriteFile: most drivers end it)
        m_shared->cancelIo();
        while (m_thread->isFinished() == false && clock.elapsed() < ms)
        {
            m_thread->wait(QDeadlineTimer(qBound(qint64(1), qint64(ms) - clock.elapsed(), qint64(100))));
            m_shared->cancelIo();
        }
    }
    const bool finished = m_thread->isFinished();
    if (finished)
    {
        // (what it said last: the copies it finished leave backup/pending)
        QCoreApplication::sendPostedEvents(this, QEvent::MetaCall);
    }
    {
        QMutexLocker locker(&m_shared->mutex);
        m_shared->cancel = true;
        m_shared->receiver = nullptr;
    }
    if (m_jobs.isEmpty() == false)
        qCInfo(lcDtc).noquote() << QStringLiteral("second copy: closing with %1 copy(ies) not done: tried again at the next start")
                                   .arg(m_jobs.size());
    if (finished)
    {
        delete m_thread;
    }
    else
    {
        // (deleting a thread that runs would end the program: it is left,
        // it touches nothing of it any more)
        qCWarning(lcDtc).noquote() << "second copy: the folder doesn't answer, its copy is left as it is";
    }
    m_thread = nullptr;
    return finished;
}

void ShowBackup::setFilesSource(const std::function<ShowFiles(const QString &)> &source)
{
    m_files = source;
}

void ShowBackup::setCurrentShow(const QString &path)
{
    const QString show = path.isEmpty() ? QString() : cleanPath(path);
    if (show == m_currentShow)
        return;
    m_currentShow = show;
    // (w6fix: another show: the copies kept aside were the pilot's until now)
    m_asideFiles.clear();
    m_asideNames.clear();
    refreshOutsideFiles();
    emit changed();
}

void ShowBackup::refreshOutsideFiles()
{
    QVariantMap outside;
    if (m_currentShow.isEmpty() == false && m_files)
    {
        const ShowFiles files = m_files(m_currentShow);
        QStringList names;
        for (const QString &file : files.outside)
            names.append(fileNameOf(file));
        QStringList pictures;
        for (const QString &file : files.pictures)
            pictures.append(fileNameOf(file));
        outside.insert(QStringLiteral("copied"), int(files.companions.size()));
        outside.insert(QStringLiteral("count"), int(files.outside.size()));
        outside.insert(QStringLiteral("files"), names);
        outside.insert(QStringLiteral("pictures"), pictures);
    }
    if (outside != m_outside)
    {
        m_outside = outside;
        emit outsideFilesChanged();
    }
}

void ShowBackup::updateWatch()
{
    if (m_busy && m_watch->isActive() == false)
        m_watch->start();
    else if (m_busy == false)
        m_watch->stop();
}

void ShowBackup::slotWatch()
{
    if (m_busy == false)
    {
        m_watch->stop();
        return;
    }
    const qint64 last = m_shared->lastProgress;
    const bool hung = last >= 0 && steadyMs() - last > s_notRespondingMs;
    if (hung == m_notResponding)
        return;
    m_notResponding = hung;
    if (hung)
    {
        m_notRespondingSince = QDateTime::currentMSecsSinceEpoch() - (steadyMs() - last);
        if (m_toldNotResponding == false)
        {
            m_toldNotResponding = true;
            qCWarning(lcDtc).noquote() << "second copy: the folder is not answering (nothing is cancelled)";
        }
    }
    emit changed();
}

void ShowBackup::apply(const BackupEvent &event)
{
    const QString key = pathKey(event.show);
    const QString name = fileNameOf(event.show);
    // (the newest job of its show: an older one being made may still answer,
    // its show's copy isn't done by it)
    auto job = m_jobs.find(key);
    if (job != m_jobs.end() && event.serial != 0 && job->serial != event.serial)
        job = m_jobs.end();
    const bool newest = job != m_jobs.end();
    auto finished = [this, &key, &event, newest]() {
        if (newest == false)
            return;
        removePending(event.show);
        removeSpool(event.show, true);
        m_jobs.remove(key);
    };
    // (a show file written during the media of another copy: that one runs)
    auto idle = [this, &event]() {
        if (event.background == false)
            m_busy = false;
    };
    switch (event.kind)
    {
    case BackupEvent::Busy:
        m_busy = true;
        m_copyingShow = event.show;
        m_copyingFile = name;
        m_progress = 0;
        m_notResponding = false;
        updateWatch();
        break;
    case BackupEvent::Progress:
        m_copyingFile = event.file;
        m_progress = event.progress;
        if (m_notResponding)
            m_notResponding = false;
        break;
    case BackupEvent::ShowCopied:
    {
        bool told = false;
        if (job != m_jobs.end())
        {
            job->showDone = true;
            if (job->saveFailed)
            {
                notice(tr("%1 couldn't be saved, but there is a copy in %2").arg(name, event.destination),
                       QStringLiteral("warning"), QStringLiteral("backup.saved"));
                told = true;
            }
            else if (job->wasBlocked)
            {
                notice(tr("Copy made in %1").arg(event.folder), QStringLiteral("info"), QStringLiteral("backup"));
                told = true;
            }
            job->blocked.clear();
            job->wasBlocked = false;
            job->saveFailed = false;
        }
        // (w6fix: by its newest copy only: an older one leaves the spool of
        // a newer Save that failed, the only place of its bytes)
        if (newest)
            removeSpool(event.show, false);
        m_logged.remove(key);
        m_folderNow = event.folder;
        const QDateTime now = QDateTime::currentDateTime();
        m_lastCopy = QVariantMap({ { "show", QFileInfo(name).completeBaseName() },
                                   { "file", event.destination },
                                   { "folder", event.folder },
                                   { "at", now.toMSecsSinceEpoch() },
                                   { "time", QLocale().toString(now.time(), QStringLiteral("HH:mm")) } });
        qCInfo(lcDtc).noquote() << QStringLiteral("second copy: %1 copied%2").arg(name,
                                       event.saveFailed ? QStringLiteral(" (its Save had failed: this copy may be the only one)")
                                       : told ? QStringLiteral(" (it had been waiting)") : QString());
        break;
    }
    case BackupEvent::Done:
        if (event.media > 0)
            qCInfo(lcDtc).noquote() << QStringLiteral("second copy: %1 file(s) of %2 copied").arg(event.media).arg(name);
        finished();
        idle();
        break;
    case BackupEvent::Held:
        if (job != m_jobs.end())
        {
            job->showDone = true;
            job->held = true;
        }
        idle();
        qCInfo(lcDtc).noquote() << "second copy:" << name << "copied; its sounds, videos and pictures wait for the end of show mode";
        break;
    case BackupEvent::Blocked:
    {
        idle();
        // (an older job of a show saved again: the newest one says it)
        if (newest == false)
            break;
        if (m_blockedSince < 0)
            m_blockedSince = QDateTime::currentMSecsSinceEpoch();
        const bool quiet = job != m_jobs.end() && job->quiet;
        if (job != m_jobs.end())
        {
            job->blocked = event.state;
            job->wasBlocked = true;
            job->quiet = true;
        }
        if (event.state == QLatin1String("waiting"))
        {
            m_reason = event.reason;
            m_reasonLabel = event.label;
            m_error.clear();
            if (quiet == false && m_toldMissing.contains(key) == false)
            {
                m_toldMissing.insert(key);
                // (w6fix) a key of its own: under «Show guardado» (it comes
                // within its moment) or after it, never in the place of the
                // note of the versions (3a) the same Save may give
                const QString text = m_reason == QLatin1String("chooseAgain")
                        ? tr("The drive «%1» is there without the folder %2: choose the folder again in Options")
                              .arg(m_reasonLabel, folderLabelPath())
                        : waitingText();
                notice(text, QStringLiteral("info"), QStringLiteral("backup"));
            }
            // (said once per state: a stick missing all night is one line,
            // not one at each retry)
            if (m_logged.value(key) != QLatin1String("waiting:") + m_reason)
            {
                m_logged.insert(key, QLatin1String("waiting:") + m_reason);
                qCInfo(lcDtc).noquote() << "second copy:" << name << "waits:"
                                        << (m_reason == QLatin1String("chooseAgain") ? "a drive with its label is there, without the folder"
                                            : m_reason == QLatin1String("folderMissing") ? "its drive is there, the folder isn't"
                                                                                         : "the folder is not there");
            }
        }
        else
        {
            m_errorKind = event.error.kind;
            m_errorCode = event.error.code;
            m_error = errorText(event.error.kind, event.error.message, event.error.file);
            if (m_toldErrors.contains(m_error) == false)
            {
                m_toldErrors.insert(m_error);
                notice(m_error, QStringLiteral("error"), QStringLiteral("backup"));
            }
            const QString failure = englishKind(event.error.kind, event.error.code);
            if (m_logged.value(key) != QLatin1String("failing:") + failure)
            {
                m_logged.insert(key, QLatin1String("failing:") + failure);
                qCWarning(lcDtc).noquote() << "second copy:" << name << "failed:" << failure;
            }
        }
        break;
    }
    case BackupEvent::Inside:
        // (w6fix: a Save of it that failed is said: nothing was copied, its
        // spool goes with the job; the work is in the show open and its
        // recovery copy)
        if (newest && job->saveFailed)
            qCInfo(lcDtc).noquote() << "second copy:" << name
                                    << "is inside the second folder: its Save had failed, nothing copied (the work is in the show open and its recovery copy)";
        else
            qCInfo(lcDtc).noquote() << "second copy:" << name << "is inside the second folder: not copied";
        finished();
        idle();
        m_inside.insert(key);
        break;
    case BackupEvent::Dropped:
        finished();
        idle();
        qCInfo(lcDtc).noquote() << "second copy:" << name << "is no longer there: its copy is forgotten";
        break;
    case BackupEvent::Identified:
        if (m_settings != nullptr && pathKey(event.file) == pathKey(m_settings->backupFolder()))
        {
            if (event.identified && event.network == false && event.volume.guid.isEmpty() == false)
                m_settings->setBackupIdentity(event.volume.guid, event.volume.label, event.relative);
            qCInfo(lcDtc).noquote() << "second copy: the folder is"
                                    << (event.identified == false ? QStringLiteral("not known (as it is)")
                                        : event.network ? QStringLiteral("on the network")
                                                        : QStringLiteral("on a %1 drive (%2)")
                                                              .arg(event.volume.removable ? QStringLiteral("removable")
                                                                                          : QStringLiteral("fixed"),
                                                                   event.volume.fileSystem));
        }
        break;
    case BackupEvent::VolumeFound:
        if (m_settings != nullptr)
            m_settings->setBackupIdentity(event.volume.guid, m_settings->backupLabel(), m_settings->backupRelative());
        m_folderNow = event.folder;
        qCInfo(lcDtc).noquote() << "second copy: its drive was found by its label (formatted again?)";
        break;
    case BackupEvent::Foreign:
    {
        // (w6fix) the pilot keeps it (the toast goes in 8 s) until another
        // show is opened or the folder is chosen again
        m_asideFiles.append(event.file);
        m_asideNames.append(event.aside);
        while (m_asideFiles.size() > 100)
        {
            m_asideFiles.removeFirst();
            m_asideNames.removeFirst();
        }
        // (one message for one copy: the files of the same copy add to it,
        // the show's first; each one alone would replace the one before)
        if (event.serial == 0 || event.serial != m_foreignSerial)
        {
            m_foreignSerial = event.serial;
            m_foreignFirst = event.file;
            m_foreignFirstAside = event.aside;
            m_foreignCount = 0;
        }
        m_foreignCount++;
        notice(asideText(m_foreignFirst, m_foreignFirstAside, m_foreignCount - 1), QStringLiteral("warning"),
               QStringLiteral("backup.foreign"));
        qCWarning(lcDtc).noquote() << "second copy:" << event.file << "had changed there since this computer wrote it: kept aside";
        break;
    }
    case BackupEvent::Restored:
        qCInfo(lcDtc).noquote() << "second copy:" << event.file << "was missing there: its last whole copy put back";
        break;
    case BackupEvent::Cancelled:
        idle();
        break;
    }
    if (m_busy == false)
    {
        m_progress = -1;
        m_notResponding = false;
        m_copyingFile.clear();
        m_copyingShow.clear();
    }
    // (nothing waits any more: no problem since...; w6b: not while a
    // screenshot shows a state, --backup-state, which has no job)
    if (blockedState().isEmpty() && m_simulated.isEmpty())
    {
        m_blockedSince = -1;
        m_reason.clear();
        m_error.clear();
    }
    m_mediaWaiting = false;
    for (const JobInfo &info : std::as_const(m_jobs))
        m_mediaWaiting = m_mediaWaiting || info.held;
    updateWatch();
    emit changed();
}

QString ShowBackup::blockedState() const
{
    QString state;
    for (const JobInfo &info : std::as_const(m_jobs))
    {
        if (info.blocked == QLatin1String("failing"))
            return info.blocked;
        if (info.blocked.isEmpty() == false)
            state = info.blocked;
    }
    return state;
}

QString ShowBackup::state() const
{
    if (m_simulated.isEmpty() == false)
        return m_simulated;
    if (active() == false)
        return QStringLiteral("off");
    if (m_busy)
        return QStringLiteral("copying");
    const QString blocked = blockedState();
    if (blocked.isEmpty() == false)
        return blocked;
    if (m_currentShow.isEmpty() == false && m_inside.contains(pathKey(m_currentShow)))
        return QStringLiteral("inside");
    return QStringLiteral("ok");
}

QString ShowBackup::folder() const
{
    return m_settings != nullptr ? nativePath(m_settings->backupFolder()) : QString();
}

QString ShowBackup::folderLabelPath() const
{
    return m_folderNow.isEmpty() ? folder() : m_folderNow;
}

QString ShowBackup::folderLabel() const
{
    const QString path = folderLabelPath();
    if (path.isEmpty())
        return QString();
    const QString label = m_settings != nullptr ? m_settings->backupLabel() : QString();
    return label.isEmpty() ? path : tr("%1 («%2»)").arg(path, label);
}

QString ShowBackup::waitingText() const
{
    if (m_reason == QLatin1String("chooseAgain"))
        return tr("The drive «%1» is there without the folder %2: choose the folder again").arg(m_reasonLabel, folderLabelPath());
    return tr("The second folder isn't there (%1): the copy is made when it's back").arg(folderLabelPath());
}

QString ShowBackup::asideText(const QString &first, const QString &aside, int more) const
{
    if (more <= 0)
        return tr("“%1” had changed in the second folder (another computer saved it): it is kept as «%2»").arg(first, aside);
    return tr("“%1” and %n more file(s) had changed in the second folder (another computer saved them): they are kept aside, with «%2» in their names",
              "", more)
        .arg(first, tr("changed on another computer"));
}

bool ShowBackup::insideSecondFolder(const QString &path)
{
    if (m_settings == nullptr)
        return false;
    const QString key = pathKey(path);
    if (m_inside.contains(key))
        return true;
    // (the paths as they are written: the worker looks at their real paths
    // at each copy too, another letter, a link. A drive at the letter of the
    // chosen folder that isn't the one of the second folder, with the same
    // folders on it: its shows aren't copied either, rare)
    const QStringList folders({ cleanPath(m_settings->backupFolder()), cleanPath(m_folderNow) });
    for (const QString &folder : folders)
    {
        if (folder.isEmpty() || relativeUnder(path, folder).isEmpty())
            continue;
        m_inside.insert(key);
        qCInfo(lcDtc).noquote() << "second copy:" << fileNameOf(path) << "is inside the second folder: not copied";
        return true;
    }
    return false;
}

QString ShowBackup::errorText(const QString &kind, const QString &message, const QString &file) const
{
    QString what;
    if (kind == QLatin1String("full"))
        what = tr("the drive is full");
    else if (kind == QLatin1String("writeProtected"))
        what = tr("the drive is write-protected");
    else if (kind == QLatin1String("denied"))
        what = tr("access denied");
    else if (kind == QLatin1String("inUse"))
        what = tr("another program has it open");
    else if (kind == QLatin1String("tooLarge"))
        what = tr("it is larger than 4 GB, more than this drive (FAT32) can keep");
    else if (kind == QLatin1String("readShow"))
        what = tr("the show couldn't be read");
    else
        what = message;
    return tr("%1 couldn't be copied to %2: %3").arg(file, folderLabelPath(), what);
}

QString ShowBackup::englishKind(const QString &kind, quint32 code)
{
    if (kind == QLatin1String("full"))
        return QStringLiteral("the drive is full");
    if (kind == QLatin1String("writeProtected"))
        return QStringLiteral("write-protected");
    if (kind == QLatin1String("denied"))
        return QStringLiteral("access denied");
    if (kind == QLatin1String("inUse"))
        return QStringLiteral("open in another program");
    if (kind == QLatin1String("tooLarge"))
        return QStringLiteral("larger than 4 GB on FAT32");
    if (kind == QLatin1String("readShow"))
        return QStringLiteral("the show could not be read");
    // (w6fix: a file here, a write the drive ended, one without a code)
    if (kind == QLatin1String("readSource"))
        return QStringLiteral("a file of the show could not be read");
    if (code == 0)
        return kind == QLatin1String("cancelled") ? QStringLiteral("the drive stopped the write")
                                                  : QStringLiteral("a file could not be read or written");
    return QStringLiteral("error 0x%1").arg(code, 0, 16);
}

QString ShowBackup::statusText() const
{
    const QString now = state();
    if (now == QLatin1String("off"))
        return m_settings != nullptr && m_settings->backupEnabled() ? tr("Choose the folder of the copy") : tr("Off");
    if (now == QLatin1String("copying"))
    {
        const QString show = QFileInfo(fileNameOf(m_copyingShow)).completeBaseName();
        if (m_notResponding)
            return tr("Copying “%1”: the folder isn't answering (since %2)")
                .arg(show, QLocale().toString(QDateTime::fromMSecsSinceEpoch(m_notRespondingSince).time(),
                                              QStringLiteral("HH:mm")));
        if (m_copyingFile.isEmpty() || m_progress < 0)
            return tr("Copying “%1”…").arg(show);
        return tr("Copying “%1” · %2 (%3 %)").arg(show, m_copyingFile).arg(qRound(m_progress * 100));
    }
    if (now == QLatin1String("waiting"))
        return waitingText();
    if (now == QLatin1String("failing"))
        return m_error;
    if (now == QLatin1String("inside"))
        return tr("This show is inside the second folder: it isn't copied");
    if (m_lastCopy.isEmpty())
        return tr("Each Save copies the show there");
    const QString show = m_lastCopy.value("show").toString();
    const QString time = m_lastCopy.value("time").toString();
    // (w6fix: they are looked at then; the copy doesn't know yet whether they changed)
    if (m_mediaWaiting)
        return tr("Last copy: “%1” at %2 · its sounds, videos and pictures, if changed, when show mode ends").arg(show, time);
    return tr("Last copy: “%1” at %2").arg(show, time);
}

QString ShowBackup::problem() const
{
    // (the pilot says since when: «Segunda copia pendiente · desde 19:09»)
    const QString now = state();
    if (now == QLatin1String("waiting"))
        return tr("Second copy pending");
    if (now == QLatin1String("failing"))
        return tr("The second copy fails");
    if (now == QLatin1String("copying") && m_notResponding)
        return tr("The second folder isn't answering");
    return QString();
}

bool ShowBackup::showPending() const
{
    if (m_simulated == QLatin1String("waiting") || m_simulated == QLatin1String("failing"))
        return true;
    if (active() == false || m_currentShow.isEmpty())
        return false;
    const auto job = m_jobs.constFind(pathKey(m_currentShow));
    if (job == m_jobs.constEnd() || job->showDone)
        return false;
    return job->blocked.isEmpty() == false || (m_notResponding && pathKey(m_copyingShow) == pathKey(m_currentShow));
}

QVariantMap ShowBackup::healthReading() const
{
    const QString now = state();
    QVariantMap reading;
    // (w6fix) the copies kept aside this session: a problem of their own (a
    // waiting or failing copy beside it is another one), told by their
    // toast; the names of the files on this screen only
    if (m_asideFiles.isEmpty() == false && active())
    {
        const QString text = tr("A copy changed on another computer was kept aside");
        reading.insert(QStringLiteral("aside"),
                       QVariantMap({ { QStringLiteral("text"), text },
                                     { QStringLiteral("detail"),
                                       asideText(m_asideFiles.first(), m_asideNames.first(), int(m_asideFiles.size()) - 1) },
                                     { QStringLiteral("remoteText"), text },
                                     { QStringLiteral("publicText"),
                                       QStringLiteral("Second copy: a file changed elsewhere was kept aside") } }));
    }
    const QString text = problem();
    if (text.isEmpty())
    {
        // ("inside" is not a problem: the show lives there)
        reading.insert(QStringLiteral("state"), now == QLatin1String("inside") ? QStringLiteral("ok") : now);
        return reading;
    }
    // (what leaves the computer, the phone and the report: never a path;
    // the pilot adds since when)
    reading.insert(QStringLiteral("state"), now == QLatin1String("copying") ? QStringLiteral("notResponding") : now);
    reading.insert(QStringLiteral("text"), text);
    reading.insert(QStringLiteral("detail"), statusText());
    reading.insert(QStringLiteral("remoteText"), text);
    if (now == QLatin1String("waiting"))
        reading.insert(QStringLiteral("publicText"), QStringLiteral("Second copy pending"));
    else if (now == QLatin1String("failing"))
        reading.insert(QStringLiteral("publicText"),
                       QStringLiteral("Second copy failing: %1").arg(englishKind(m_errorKind, m_errorCode)));
    else
        reading.insert(QStringLiteral("publicText"), QStringLiteral("Second folder not answering"));
    return reading;
}

void ShowBackup::simulate(const QString &state)
{
    const QDateTime now = QDateTime::currentDateTime();
    m_simulated.clear();
    if (state == QLatin1String("waiting"))
    {
        m_simulated = state;
        m_reason = QStringLiteral("notMounted");
        m_blockedSince = now.addSecs(-12 * 60).toMSecsSinceEpoch();
    }
    else if (state == QLatin1String("failing"))
    {
        m_simulated = state;
        m_errorKind = QStringLiteral("full");
        m_errorCode = 0;
        m_blockedSince = now.addSecs(-3 * 60).toMSecsSinceEpoch();
        m_error = errorText(m_errorKind, QString(),
                            m_currentShow.isEmpty() ? QStringLiteral("Show.qxw") : fileNameOf(m_currentShow));
    }
    else if (state == QLatin1String("copying"))
    {
        m_simulated = state;
        m_busy = true;
        m_copyingShow = m_currentShow.isEmpty() ? QStringLiteral("Show.qxw") : m_currentShow;
        m_copyingFile = QStringLiteral("Intro.wav");
        m_progress = 0.42;
    }
    else if (state == QLatin1String("ok"))
    {
        m_simulated = state;
        m_lastCopy = QVariantMap({ { "show", QFileInfo(fileNameOf(m_currentShow)).completeBaseName() },
                                   { "folder", folder() },
                                   { "at", now.toMSecsSinceEpoch() },
                                   { "time", QLocale().toString(now.time(), QStringLiteral("HH:mm")) } });
    }
    emit changed();
}
