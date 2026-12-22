/*
  DMX Total Control
  livesnapshot.cpp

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

#include <QCryptographicHash>
#include <QDeadlineTimer>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QWaitCondition>
#include <QJsonArray>
#include <QDateTime>
#include <QFileInfo>
#include <QThread>
#include <QMutex>
#include <QTimer>
#include <QFile>
#include <QUuid>
#include <QDir>
#include <algorithm>
#include <atomic>

#include "livesnapshot.h"
#include "playbackmanager.h"
#include "safetymanager.h"
#include "controlmapper.h"
#include "drivecontrol.h"
#include "showsurface.h"
#include "zonemanager.h"
#include "livemixer.h"
#include "sessionlog.h"
#include "dtccore.h"
#include "dtcpaths.h"
#include "zone.h"

#include "qlcconfig.h"
#include "function.h"
#include "fixture.h"
#include "cuelist.h"
#include "show.h"
#include "doc.h"

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#else
#include <unistd.h>
#endif

/*********************************************************************
 * The writer thread
 *********************************************************************/

/** Writes the slot files, one at a time, the newest only: a payload handed
 *  over while one is written replaces the one that waits */
class LiveSnapshotWriter : public QThread
{
public:
    explicit LiveSnapshotWriter(const QString &folder)
        : m_folder(folder)
    {
        setObjectName(QStringLiteral("dtc-live-writer"));
    }

    ~LiveSnapshotWriter() override
    {
        finish();
    }

    void post(quint64 seq, const QByteArray &bytes)
    {
        QMutexLocker locker(&m_mutex);
        m_seq = seq;
        m_bytes = bytes;
        m_hasJob = true;
        m_wake.wakeOne();
    }

    /** What waits is not written */
    void drop()
    {
        QMutexLocker locker(&m_mutex);
        m_hasJob = false;
        m_bytes.clear();
    }

    bool waitIdle(int ms)
    {
        QDeadlineTimer deadline(ms);
        QMutexLocker locker(&m_mutex);
        while (m_hasJob || m_busy)
        {
            if (m_idle.wait(&m_mutex, deadline) == false)
                return m_hasJob == false && m_busy == false;
        }
        return true;
    }

    /** What waits is written, then the thread ends */
    void finish()
    {
        {
            QMutexLocker locker(&m_mutex);
            m_quit = true;
            m_wake.wakeAll();
        }
        wait();
    }

    int failures() const { return m_failures.load(); }
    int writes() const { return m_writes.load(); }
    /** The number of the last write that failed (0: none) */
    quint64 failedSeq() const { return m_failedSeq.load(); }
    void setDelay(int ms) { m_delay.store(ms); }
    /** Tests: the next write fails (a disk that refuses it) */
    void failNext() { m_failNext.store(true); }

protected:
    void run() override
    {
        for (;;)
        {
            quint64 seq = 0;
            QByteArray bytes;
            {
                QMutexLocker locker(&m_mutex);
                while (m_hasJob == false && m_quit == false)
                    m_wake.wait(&m_mutex);
                if (m_hasJob == false)
                    break;
                seq = m_seq;
                bytes = m_bytes;
                m_hasJob = false;
                m_bytes.clear();
                m_busy = true;
            }
            const int delay = m_delay.load();
            if (delay > 0)
                QThread::msleep(ulong(delay));
            // (w2fix: a failed one names its number: the next tick writes it
            // again, in the other slot)
            if (m_failNext.exchange(false) == false && writeSlot(seq, bytes))
            {
                m_failures.store(0);
                m_writes.fetch_add(1);
            }
            else
            {
                m_failures.fetch_add(1);
                m_failedSeq.store(seq);
            }
            QMutexLocker locker(&m_mutex);
            m_busy = false;
            m_idle.wakeAll();
        }
        QMutexLocker locker(&m_mutex);
        m_idle.wakeAll();
    }

private:
    /** One slot, in place: truncated, written, flushed to the disk (no
     *  rename: an antivirus or the indexer holding the file makes it fail
     *  now and then). Cut halfway, its length or SHA-1 is wrong: the reader
     *  takes the other one */
    bool writeSlot(quint64 seq, const QByteArray &bytes) const
    {
        const QString path = LiveSnapshot::slotFiles(m_folder).at(seq % 2 == 1 ? 0 : 1);
#if defined(Q_OS_WIN)
        HANDLE file = CreateFileW(reinterpret_cast<const wchar_t *>(QDir::toNativeSeparators(path).utf16()),
                                  GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, CREATE_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return false;
        const char *data = bytes.constData();
        qint64 left = bytes.size();
        bool ok = true;
        while (left > 0)
        {
            DWORD done = 0;
            if (WriteFile(file, data, DWORD(qMin<qint64>(left, 1 << 20)), &done, nullptr) == FALSE || done == 0)
            {
                ok = false;
                break;
            }
            data += done;
            left -= done;
        }
        ok = ok && FlushFileBuffers(file) != FALSE;
        CloseHandle(file);
        return ok;
#else
        QFile file(path);
        if (file.open(QIODevice::WriteOnly | QIODevice::Truncate) == false)
            return false;
        bool ok = file.write(bytes) == bytes.size() && file.flush();
        ok = ok && ::fsync(file.handle()) == 0;
        file.close();
        return ok;
#endif
    }

    const QString m_folder;
    QMutex m_mutex;
    QWaitCondition m_wake;
    QWaitCondition m_idle;
    quint64 m_seq = 0;
    QByteArray m_bytes;
    bool m_hasJob = false;
    bool m_busy = false;
    bool m_quit = false;
    std::atomic<int> m_failures { 0 };
    std::atomic<int> m_writes { 0 };
    std::atomic<int> m_delay { 0 };
    std::atomic<quint64> m_failedSeq { 0 };
    std::atomic<bool> m_failNext { false };
};

/*********************************************************************
 * The slot files
 *********************************************************************/

namespace
{

const QByteArray kMagic("DTC-LIVE");

/** The ids of a set in their order (the payload is the same each time) */
QList<quint32> sorted(const QList<quint32> &ids)
{
    QList<quint32> list = ids;
    std::sort(list.begin(), list.end());
    return list;
}

/** The number of the cue a cuelist plays ("2.5"), empty for none */
QString cueNumberOf(Cuelist *cl, int index)
{
    if (index < 0 || index >= cl->cueCount())
        return QString();
    return Cuelist::numberToString(cl->cueAt(index).number);
}

} // namespace

QString LiveSnapshot::defaultFolder()
{
    // (w7: in the data folder, or a test copy's own)
    return QDir(DtcPaths::dataFolder()).filePath(QStringLiteral("live"));
}

QStringList LiveSnapshot::slotFiles(const QString &folder)
{
    const QDir dir(folder);
    return { dir.filePath(QStringLiteral("live-a.dtc")), dir.filePath(QStringLiteral("live-b.dtc")) };
}

QByteArray LiveSnapshot::encode(quint64 seq, const QByteArray &payload)
{
    QByteArray file = kMagic + ' ' + QByteArray::number(kFormat) + ' ' + QByteArray::number(seq) + ' ' +
                      QByteArray::number(payload.size()) + ' ' +
                      QCryptographicHash::hash(payload, QCryptographicHash::Sha1).toHex() + '\n';
    file += payload;
    return file;
}

bool LiveSnapshot::decode(const QByteArray &file, quint64 *seq, QByteArray *payload, quint64 *headerSeq)
{
    const qsizetype end = file.indexOf('\n');
    if (end <= 0 || end > 200)
        return false;
    const QList<QByteArray> header = file.left(end).split(' ');
    if (header.count() != 5 || header.at(0) != kMagic)
        return false;
    bool ok = false;
    const quint64 number = header.at(2).toULongLong(&ok);
    if (ok == false)
        return false;
    if (headerSeq != nullptr)
        *headerSeq = number;
    // (a newer format is never half-read)
    if (header.at(1) != QByteArray::number(kFormat))
        return false;
    const qint64 length = header.at(3).toLongLong(&ok);
    const QByteArray body = file.mid(end + 1);
    if (ok == false || length < 0 || body.size() != length)
        return false;
    if (QCryptographicHash::hash(body, QCryptographicHash::Sha1).toHex() != header.at(4))
        return false;
    if (seq != nullptr)
        *seq = number;
    if (payload != nullptr)
        *payload = body;
    return true;
}

LiveSnapshot::Read LiveSnapshot::read(const QString &folder)
{
    Read best;
    const QStringList files = slotFiles(folder);
    for (int i = 0; i < files.count(); i++)
    {
        QFile file(files.at(i));
        // (a slot is a few KB: anything huge isn't one)
        if (file.size() > 16 * 1024 * 1024 || file.open(QIODevice::ReadOnly) == false)
            continue;
        const QByteArray bytes = file.readAll();
        quint64 seq = 0, headerSeq = 0;
        QByteArray payload;
        const bool whole = decode(bytes, &seq, &payload, &headerSeq);
        best.highestSeq = qMax(best.highestSeq, headerSeq);
        if (whole == false)
            continue;
        QJsonParseError error;
        const QJsonDocument json = QJsonDocument::fromJson(payload, &error);
        if (error.error != QJsonParseError::NoError || json.isObject() == false ||
            json.object().value("format").toInt() != kFormat)
            continue;
        if (best.valid && seq <= best.seq)
            continue;
        best.valid = true;
        best.seq = seq;
        best.snapshot = json.object();
        best.slot = QFileInfo(files.at(i)).fileName();
    }
    return best;
}

bool LiveSnapshot::playsSomething(const QJsonObject &snapshot)
{
    for (const QJsonValue &group : snapshot.value("zones").toObject().value("groups").toArray())
    {
        if (group.toObject().value("scenes").toArray().isEmpty() == false ||
            group.toObject().value("cuelists").toArray().isEmpty() == false)
            return true;
    }
    return snapshot.value("functions").toArray().isEmpty() == false ||
           snapshot.value("cuelists").toArray().isEmpty() == false ||
           snapshot.value("surface").toObject().value("held").toArray().isEmpty() == false;
}

/*********************************************************************
 * The snapshot
 *********************************************************************/

LiveSnapshot::LiveSnapshot(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
    , m_timer(new QTimer(this))
    , m_startHold(new QTimer(this))
{
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &LiveSnapshot::tick);
    // (no question asked after a crash: the writer goes on by itself)
    m_startHold->setSingleShot(true);
    connect(m_startHold, &QTimer::timeout, this, [this]() {
        if (m_held)
        {
            qCInfo(lcDtc) << "live snapshot: no question about the last session, written again";
            setHeld(false);
        }
    });
    // the show as last loaded or saved here (its file is not read each tick)
    connect(m_core, &DtcCore::fileNameChanged, this, &LiveSnapshot::slotFileChanged);
    connect(m_core, &DtcCore::modifiedChanged, this, &LiveSnapshot::slotFileChanged);
    // (when the show stop was put)
    if (SafetyManager *safety = m_core->safety())
    {
        connect(safety, &SafetyManager::showStopChanged, this, [this, safety]() {
            m_showStopAt = safety->showStop() ? (m_showStopAt > 0 ? m_showStopAt : now()) : 0;
        });
    }
    m_epochAtSurfaceClock = now() - (m_core->surface() != nullptr ? m_core->surface()->clock() : 0);
}

LiveSnapshot::~LiveSnapshot()
{
    m_timer->stop();
    if (m_writer != nullptr)
    {
        m_writer->finish();
        delete m_writer;
        m_writer = nullptr;
    }
}

qint64 LiveSnapshot::now() const
{
    return m_clock ? m_clock() : QDateTime::currentMSecsSinceEpoch();
}

void LiveSnapshot::setClockForTest(const std::function<qint64()> &now)
{
    m_clock = now;
    m_epochAtSurfaceClock = this->now() - (m_core->surface() != nullptr ? m_core->surface()->clock() : 0);
}

void LiveSnapshot::setWriteDelayForTest(int ms)
{
    if (m_writer != nullptr)
        m_writer->setDelay(ms);
}

int LiveSnapshot::writesForTest() const
{
    return m_writer != nullptr ? m_writer->writes() : 0;
}

void LiveSnapshot::failNextWriteForTest()
{
    if (m_writer != nullptr)
        m_writer->failNext();
}

void LiveSnapshot::setEnabled(bool enabled, const QString &folder)
{
    if (enabled == m_enabled)
        return;
    if (enabled == false)
    {
        m_timer->stop();
        m_startHold->stop();
        if (m_writer != nullptr)
        {
            m_writer->finish();
            delete m_writer;
            m_writer = nullptr;
        }
        m_enabled = false;
        emit enabledChanged();
        return;
    }

    m_folder = folder.isEmpty() ? defaultFolder() : folder;
    QDir().mkpath(m_folder);
    // what the session before left, and this one numbers on from it (the
    // newest is always the highest number)
    const Read before = read(m_folder);
    m_previous = before.valid ? before.snapshot : QJsonObject();
    m_previousSeq = before.valid ? before.seq : 0;
    m_seq = before.highestSeq;
    m_session = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_last.clear();
    m_lastAt = 0;
    m_origins.clear();
    m_writer = new LiveSnapshotWriter(m_folder);
    m_writer->start(QThread::LowPriority);
    m_enabled = true;
    slotFileChanged();

    // something to bring back (12 hours at most): it stays on the disk
    // until the question after the crash is answered
    const qint64 age = now() - m_previous.value("takenAt").toInteger();
    if (playsSomething(m_previous) && age <= 12LL * 3600 * 1000)
    {
        m_held = true;
        m_startHold->start(kStartHoldMs);
    }
    qCInfo(lcDtc, "live snapshot: on (the last one %s)", m_previous.isEmpty() ? "none"
                   : playsSomething(m_previous) ? "with something playing" : "with nothing playing");
    m_timer->start();
    emit enabledChanged();
}

void LiveSnapshot::setHeld(bool held)
{
    m_startHold->stop();
    if (held == m_held)
        return;
    m_held = held;
    // (written at the next tick, with the next number)
    if (held == false)
    {
        m_last.clear();
        m_lastAt = 0;
    }
}

void LiveSnapshot::stop()
{
    m_timer->stop();
    m_startHold->stop();
}

void LiveSnapshot::end()
{
    stop();
    if (m_writer != nullptr)
    {
        m_writer->finish();
        delete m_writer;
        m_writer = nullptr;
    }
    // the real end: a clean exit offers nothing
    if (m_enabled && m_keepFiles == false)
    {
        for (const QString &file : slotFiles(m_folder))
            QFile::remove(file);
    }
    m_enabled = false;
}

bool LiveSnapshot::waitForWriter(int ms)
{
    return m_writer == nullptr || m_writer->waitIdle(ms);
}

void LiveSnapshot::slotFileChanged()
{
    // (a show saved: modified no more)
    const QString path = m_core->fileName();
    if (path == m_statPath && m_core->modified())
        return;
    m_statPath = path;
    const QFileInfo info(path);
    const bool exists = path.isEmpty() == false && info.exists();
    m_fileSize = exists ? info.size() : -1;
    m_fileModified = exists ? info.lastModified().toMSecsSinceEpoch() : -1;
}

QByteArray LiveSnapshot::serialize(const QJsonObject &payload)
{
    return QJsonDocument(payload).toJson(QJsonDocument::Compact);
}

qint64 LiveSnapshot::steadyOrigin(quint32 fid, qint64 origin)
{
    // (the ticks of the engine and the wall clock drift apart a little: a
    // running super scene doesn't change the snapshot every second)
    auto it = m_origins.find(fid);
    if (it != m_origins.end() && qAbs(it.value() - origin) < 1000)
        return it.value();
    m_origins.insert(fid, origin);
    return origin;
}

QJsonObject LiveSnapshot::build()
{
    Doc *doc = m_core->doc();
    ZoneManager *zones = m_core->zones();
    PlaybackManager *playbacks = m_core->playbacks();
    ShowSurface *surface = m_core->surface();
    SafetyManager *safety = m_core->safety();
    PatchManager *patch = m_core->patch();
    const qint64 takenAt = now();

    QJsonObject root;
    root.insert("format", kFormat);
    root.insert("app", QString(APPVERSION));
    root.insert("session", m_session);

    // the show: its file as this session last loaded or saved it
    const QString path = m_core->fileName();
    if (path != m_statPath)
        slotFileChanged();
    int protectedCount = 0;
    for (Fixture *fxi : doc->fixtures())
        protectedCount += patch != nullptr && patch->isProtected(fxi->id()) ? 1 : 0;
    QJsonObject show({ { "path", path },
                       { "title", path.isEmpty() ? QString() : QFileInfo(path).completeBaseName() },
                       { "fileSize", m_fileSize }, { "fileModified", m_fileModified },
                       { "modified", m_core->modified() }, { "protectedCount", protectedCount },
                       { "parks", safety != nullptr ? safety->parkedCount() : 0 } });
    // (Parte 2 · 3a, w3fix) a previous version open is untitled, but it is a
    // file: after a crash it opens again as that version (its path stays
    // empty: an untitled show is still never the same as another)
    if (m_core->isVersion() && path.isEmpty())
    {
        show.insert("version", QFileInfo(m_core->versionFile()).absoluteFilePath());
        show.insert("title", m_core->showTitle());
    }
    root.insert("show", show);

    // the output: a fade to black ends in Blackout; armed is information only
    const bool fadingToBlack = safety != nullptr && safety->fadingToBlack();
    const bool showStop = safety != nullptr && safety->showStop();
    QJsonObject output({ { "grandMaster", m_core->grandMaster() },
                         { "blackout", m_core->blackout() || fadingToBlack },
                         { "showStop", showStop },
                         { "armed", safety != nullptr && safety->armed() } });
    if (showStop && m_showStopAt > 0)
        output.insert("showStopAt", m_showStopAt);
    root.insert("output", output);

    root.insert("rhythm", QJsonObject({ { "bpm", m_core->exactBpm() }, { "buttons", m_core->pressMode() },
                                        { "pulse", m_core->drive() != nullptr && m_core->drive()->pulseEnabled() } }));

    // what a flash holds plays only while held (the SHOW, the phone, a pad,
    // Live), what it started too; what a fader of the SHOW holds up is in
    // the surface. While Stop all fades it out, nothing plays (the operator
    // stopped it): only what the faders hold up, which it doesn't stop
    QSet<quint32> flashes = surface->flashScenes();
    flashes.unite(m_core->mapping()->flashScenes());
    for (int i = 0; i < zones->count(); i++)
        flashes.unite(zones->zone(i)->pressedFlashes());
    const QSet<quint32> held = surface->heldScenes();
    const bool stopping = m_core->stopFading();

    QHash<quint32, qint64> origins;
    // a super scene: where it is (running: when it would have started had it
    // never paused; paused: how far it got)
    auto position = [&](Function *f, QJsonObject &entry) {
        Show *show = qobject_cast<Show *>(f);
        // (one on the timecode goes where that is)
        if (show == nullptr || show->followsTimecode())
            return;
        quint32 ms = 0;
        if (show->position(&ms) == false)
        {
            // (the timer thread holds it right now: as it was)
            if (m_origins.contains(f->id()) && f->isPaused() == false)
            {
                entry.insert("originMs", m_origins.value(f->id()));
                origins.insert(f->id(), m_origins.value(f->id()));
            }
            return;
        }
        if (f->isPaused())
        {
            entry.insert("elapsedMs", qint64(ms));
            return;
        }
        const qint64 origin = steadyOrigin(f->id(), takenAt - qint64(ms));
        origins.insert(f->id(), origin);
        entry.insert("originMs", origin);
    };
    // paused on its own (not by «Pausar todo», nor waiting for its second press)
    auto pausedOnItsOwn = [zones](Function *f) {
        return f->isPaused() && zones->pausedByAll(f->id()) == false;
    };
    auto described = [](Function *f) {
        return QJsonObject({ { "fid", qint64(f->id()) }, { "type", Function::typeToString(f->type()) },
                             { "name", f->name() } });
    };

    QSet<quint32> seen;
    QJsonArray groups;
    for (int i = 0; i < zones->count(); i++)
    {
        Zone *zone = zones->zone(i);
        QJsonArray scenes, lists;
        for (const quint32 fid : sorted(stopping ? QList<quint32>() : zone->activeFunctions()))
        {
            Function *f = doc->function(fid);
            if (f == nullptr || seen.contains(fid) || held.contains(fid) || zone->isHeld(fid) || flashes.contains(fid))
                continue;
            seen.insert(fid);
            QJsonObject entry = described(f);
            entry.insert("paused", pausedOnItsOwn(f) && zone->isWaiting(fid) == false);
            if (Cuelist *cl = qobject_cast<Cuelist *>(f))
            {
                const Cuelist::Status status = cl->status();
                entry.insert("cueUid", qint64(status.currentUid));
                entry.insert("cueNumber", cueNumberOf(cl, status.current));
                lists.append(entry);
                continue;
            }
            // its live controls (the show has them too: not when unsaved)
            const QVariantMap options = zone->options(fid);
            if (options.value("dimmer").toDouble() != 1.0)
                entry.insert("dimmer", options.value("dimmer").toDouble());
            if (options.value("speed").toDouble() != 1.0)
                entry.insert("speed", options.value("speed").toDouble());
            if (options.value("phase").toInt() != 0)
                entry.insert("phase", options.value("phase").toInt());
            if (options.value("size").toDouble() != 1.0)
                entry.insert("size", options.value("size").toDouble());
            if (options.value("fadeSpeed").toDouble() != 1.0)
                entry.insert("fadeSpeed", options.value("fadeSpeed").toDouble());
            position(f, entry);
            scenes.append(entry);
        }
        if (scenes.isEmpty() && lists.isEmpty() && zone->master() >= 1.0)
            continue;
        groups.append(QJsonObject({ { "id", qint64(zone->id()) }, { "name", zone->name() }, { "master", zone->master() },
                                    { "scenes", scenes }, { "cuelists", lists } }));
    }
    root.insert("zones", QJsonObject({ { "paused", zones->paused() }, { "groups", groups } }));

    // the rest that plays on its own: a button, a playback, the editors (not
    // what plays inside another one: its steps, its tracks come with it)
    QJsonArray functions, cuelists;
    QList<quint32> ids;
    if (stopping == false)
    {
        for (Function *f : doc->functions())
            ids.append(f->id());
    }
    for (const quint32 fid : sorted(ids))
    {
        Function *f = doc->function(fid);
        if (f == nullptr || seen.contains(fid) || f->stopped() || f->isVisible() == false ||
            DtcCore::playsOnItsOwn(f) == false || held.contains(fid) || flashes.contains(fid) ||
            playbacks->startedByFlash(fid))
            continue;
        const bool playback = f->isStartedBy(PlaybackManager::playbackParent());
        QJsonObject entry = described(f);
        entry.insert("paused", pausedOnItsOwn(f));
        entry.insert("level", playback ? playbacks->functionLevel(fid) : 1.0);
        if (Cuelist *cl = qobject_cast<Cuelist *>(f))
        {
            const Cuelist::Status status = cl->status();
            entry.insert("cueUid", qint64(status.currentUid));
            entry.insert("cueNumber", cueNumberOf(cl, status.current));
            entry.insert("playback", playback);
            cuelists.append(entry);
            continue;
        }
        entry.insert("by", playback ? QStringLiteral("playback") : QStringLiteral("master"));
        position(f, entry);
        functions.append(entry);
    }
    root.insert("functions", functions);
    root.insert("cuelists", cuelists);
    // (the super scenes no longer running are forgotten)
    m_origins = origins;

    root.insert("playbacks", QJsonObject({ { "page", playbacks->currentPage() }, { "cueSpeed", playbacks->cueSpeed() } }));
    root.insert("surface", surface->liveState(m_epochAtSurfaceClock, flashes));

    // the mixers that change something; never a flash (momentary). (w2fix)
    // Nor what a button of the mappings in its «flash» mode holds (a pad
    // held on Full or the strobe): off, as its release leaves it
    const QSet<QPair<int, QString>> heldKeys = m_core->mapping()->heldMixerKeys();
    QJsonArray mixers;
    for (const QVariant &value : m_core->mixer()->mixers())
    {
        QVariantMap m = value.toMap();
        const int id = m.value("id").toInt();
        for (const char *key : { "full", "strobe", "fullExclusive", "blackout" })
        {
            if (heldKeys.contains({ id, QString::fromLatin1(key) }))
                m.insert(QString::fromLatin1(key), false);
        }
        const bool neutral = qFuzzyCompare(m.value("dimmer").toDouble(), 1.0) && m.value("colour").toBool() == false &&
                             m.value("strobe").toBool() == false && m.value("full").toBool() == false &&
                             m.value("blackout").toBool() == false && m.value("fullExclusive").toBool() == false;
        if (neutral)
            continue;
        mixers.append(QJsonObject({ { "id", id }, { "name", id == -1 ? QString() : m.value("name").toString() },
                                    { "dimmer", m.value("dimmer").toDouble() }, { "colour", m.value("colour").toBool() },
                                    { "hue", m.value("hue").toDouble() }, { "saturation", m.value("saturation").toDouble() },
                                    { "strobe", m.value("strobe").toBool() }, { "strobeHz", m.value("strobeHz").toDouble() },
                                    { "full", m.value("full").toBool() }, { "blackout", m.value("blackout").toBool() },
                                    { "fullExclusive", m.value("fullExclusive").toBool() } }));
    }
    root.insert("mixer", mixers);
    return root;
}

void LiveSnapshot::tick()
{
    if (m_enabled == false || m_writer == nullptr)
        return;
    checkFailures();
    // (w2fix: the last one handed over couldn't be written: again now, with
    // the next number, not a minute later)
    if (m_seq != 0 && m_writer->failedSeq() == m_seq)
        m_last.clear();
    // (the question after a crash stands: what it asks about stays on the
    // disk; a show half loaded isn't what plays)
    if (m_held || m_core->doc()->isClearingOrLoading())
        return;
    // (w2fix) the Flash of a fader of the SHOW (or of the phone) is held:
    // what it lifts plays only while it is held, and nothing that comes
    // back may come back lifted. What was written before the press stays,
    // until it is let go (a release lost: a while at most)
    if (ShowSurface *surface = m_core->surface())
    {
        if (surface->faderFlashHeld())
            return;
    }
    const QJsonObject payload = build();
    if (serialize(payload) == m_last && now() - m_lastAt < kKeepAliveMs)
        return;
    write(payload, false);
}

void LiveSnapshot::write(QJsonObject payload, bool wait)
{
    m_last = serialize(payload);
    m_lastAt = now();
    payload.insert("takenAt", m_lastAt);
    m_seq++;
    m_writer->post(m_seq, encode(m_seq, serialize(payload)));
    emit written(m_seq);
    if (wait)
        m_writer->waitIdle(500);
}

void LiveSnapshot::invalidate(const QString &showPath)
{
    if (m_enabled == false || m_writer == nullptr)
        return;
    // what waits is of the show that goes
    m_writer->drop();
    if (m_held)
        return;
    // nothing plays, of the show being opened (its file as it is now)
    QJsonObject payload = build();
    payload.insert("zones", QJsonObject({ { "paused", false }, { "groups", QJsonArray() } }));
    payload.insert("functions", QJsonArray());
    payload.insert("cuelists", QJsonArray());
    payload.insert("mixer", QJsonArray());
    QJsonObject surface = payload.value("surface").toObject();
    surface.insert("held", QJsonArray());
    surface.insert("timers", QJsonArray());
    surface.insert("moveSpeeds", QJsonArray());
    surface.insert("sceneDimmers", QJsonArray());
    payload.insert("surface", surface);
    QJsonObject output = payload.value("output").toObject();
    output.insert("showStop", false);
    output.remove("showStopAt");
    payload.insert("output", output);
    const QFileInfo info(showPath);
    const bool exists = showPath.isEmpty() == false && info.exists();
    payload.insert("show", QJsonObject({ { "path", showPath },
                                         { "title", showPath.isEmpty() ? QString() : info.completeBaseName() },
                                         { "fileSize", exists ? info.size() : -1 },
                                         { "fileModified", exists ? info.lastModified().toMSecsSinceEpoch() : -1 },
                                         { "modified", false }, { "protectedCount", 0 }, { "parks", 0 } }));
    write(payload, true);
}

void LiveSnapshot::checkFailures()
{
    const int failures = m_writer != nullptr ? m_writer->failures() : 0;
    if (failures >= 10 && m_writeFailed == false)
    {
        m_writeFailed = true;
        qCWarning(lcDtc, "live snapshot: %d writes in a row failed", failures);
        emit writeFailedChanged();
    }
    else if (failures == 0 && m_writeFailed)
    {
        m_writeFailed = false;
        qCInfo(lcDtc) << "live snapshot: written again";
        emit writeFailedChanged();
    }
}
