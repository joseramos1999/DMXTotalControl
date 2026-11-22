/*
  DMX Total Control
  startupstate.cpp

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

#include <QFileInfo>
#include <QSettings>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QUrl>

#include "startupstate.h"
#include "livesnapshot.h"
#include "liveresume.h"
#include "safetymanager.h"
#include "sessionlog.h"
#include "iomanager.h"
#include "dtccore.h"

#include "inputoutputmap.h"
#include "outputpatch.h"
#include "doc.h"

namespace
{

/* the plugin of the DMX USB interfaces */
const char *const KDmxUsb = "DMX USB";
/* «Volver a abrir el programa tras un fallo» */
const char *const KRestartOption = "crash/restartAfterFault";

/* A file as one key, however its path is written (as DtcCore keeps them) */
QString keyOf(const QString &path)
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

/* $file is in $folder or below */
bool isUnder(const QString &file, const QString &folder)
{
    if (file.isEmpty() || folder.isEmpty())
        return false;
    const QString key = keyOf(file);
    const QString root = keyOf(folder);
    return key.startsWith(root + QLatin1Char('/'));
}

/* "while opening EDC.qxw" */
QString phaseOf(const SessionGuard::Previous &p)
{
    if (p.starting)
        return QStringLiteral(" while starting");
    if (p.opening)
        return QStringLiteral(" while opening ") + QFileInfo(p.openingFile).fileName() +
               (p.openingCopy ? QStringLiteral(" (a recovery copy)") : QString());
    if (p.resuming)
        return QStringLiteral(" while bringing back what was playing");
    if (p.closing)
        return QStringLiteral(" while closing");
    return QString();
}

} // namespace

StartupState::StartupState(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
    , m_openingTimer(new QTimer(this))
{
    m_openingTimer->setSingleShot(true);
    connect(m_openingTimer, &QTimer::timeout, this, []() { SessionGuard::clearOpening(); });
    for (const int ms : kRescanMs)
        m_rescanDelays.append(ms);
    // «Volver a lo que sonaba» runs, and the 10 s after it: the marker
    // (a crash meanwhile doesn't offer it again, nor the show stop)
    if (LiveResume *resume = m_core->liveResume())
    {
        connect(resume, &LiveResume::resumingStarted, this, []() { SessionGuard::setResuming(true); });
        connect(resume, &LiveResume::resumingEnded, this, []() { SessionGuard::setResuming(false); });
        connect(resume, &LiveResume::offerChanged, this, &StartupState::slotOfferChanged);
    }
    // (w2fix) the show stop of this session, for the next start: a snapshot
    // this one keeps held while it offers it doesn't say it
    if (SafetyManager *safety = m_core->safety())
    {
        connect(safety, &SafetyManager::showStopChanged, this, [this, safety]() {
            // (Parte 2 · 3a, w3fix: of a previous version open, its file)
            SessionGuard::setShowStop(safety->showStop(), m_core->fileName().isEmpty() && m_core->isVersion()
                                                              ? m_core->versionFile() : m_core->fileName());
        });
    }
    // (a copy recovered, discarded or put aside: older ones may have gone
    // aside too; once the call is over)
    connect(m_core, &DtcCore::hasRecoveryChanged, this, &StartupState::refreshAsideCopies, Qt::QueuedConnection);
    refreshAsideCopies();
}

StartupState::~StartupState()
{
    m_openingTimer->stop();
}

/*********************************************************************
 * The decision
 *********************************************************************/

StartupState::Decision StartupState::decide(const Input &in)
{
    Decision d;
    const SessionGuard::Previous &p = in.previous;
    const QString end = in.end.kind;
    // G: a clean end (or one for an update): nothing, but a copy left
    if (p.unclean == false || end == QLatin1String("update"))
    {
        d.kind = in.hasCopy ? QStringLiteral("copy") : QStringLiteral("none");
        d.why = p.unclean ? QStringLiteral("closed for an update") : QStringLiteral("a clean end");
        return d;
    }
    // (the devices the program that died held)
    d.rescans = true;
    // C: what it was bringing back is never offered again
    if (p.resuming)
    {
        d.kind = QStringLiteral("resuming");
        d.why = QStringLiteral("it closed while bringing back what was playing");
        return d;
    }
    // A, B: the show (or the copy) it was opening. A show stays closed only
    // after a fault, or the second time in a row: a power cut while a laptop
    // opens its show must not leave the stage dark
    if (p.opening && p.openingFile.isEmpty() == false)
    {
        d.kind = QStringLiteral("opening");
        d.heldBack = p.openingCopy == false &&
                     (end == QLatin1String("fault") || in.openingCrashes >= 2);
        d.why = p.openingCopy ? QStringLiteral("it closed while opening a recovery copy")
              : d.heldBack ? QStringLiteral("it closed while opening a show: not opened by itself")
                           : QStringLiteral("it closed while opening a show: opened again");
        return d;
    }
    // (the operator was closing it: nothing to bring back)
    if (p.closing && end != QLatin1String("windows"))
    {
        d.kind = in.hasCopy ? QStringLiteral("copy") : QStringLiteral("notice");
        d.why = QStringLiteral("it closed while closing");
        return d;
    }

    // D, E, F: what played, the copy of its show
    d.restoreShowStop = true;
    qint64 closedAt = in.end.lastAt.isValid() ? in.end.lastAt.toMSecsSinceEpoch() : -1;
    const QString shotShow = LiveResume::showPathOf(in.snapshot);
    // (Parte 2 · 3a, w3fix: a previous version open, untitled: its file)
    const QString shotVersion = shotShow.isEmpty() ? LiveResume::versionOf(in.snapshot) : QString();
    const QString shotReopen = shotShow.isEmpty() ? shotVersion : shotShow;
    // (w2fix) a snapshot older than the session before: that session held it
    // while it offered it, and closed meanwhile. It is as old as it is (not
    // as the end of that session's log), and the show stop that comes back
    // is the one that session had on when it closed, on that show
    const qint64 takenAt = in.snapshot.value("takenAt").toInteger();
    d.heldSnapshot = in.snapshot.isEmpty() == false && takenAt > 0 && p.startedAt > 0 && takenAt < p.startedAt;
    if (d.heldSnapshot)
    {
        d.showStopOn = p.showStop && shotReopen.isEmpty() == false && keyOf(p.showStopShow) == keyOf(shotReopen);
        closedAt = -1;
    }
    else
    {
        d.showStopOn = in.snapshot.value("output").toObject().value("showStop").toBool();
    }
    bool sameShow = false;
    // (w3fix: the untitled copy of a previous version goes with a snapshot of
    // that version, never with a plain untitled show's, nor the other way)
    if (in.hasCopy && in.snapshot.isEmpty() == false)
        sameShow = shotVersion.isEmpty() == false ? in.copyShow.isEmpty() && in.copyVersion.isEmpty() == false &&
                                                        keyOf(in.copyVersion) == keyOf(shotVersion)
                 : shotShow.isEmpty() ? in.copyShow.isEmpty() && in.copyVersion.isEmpty()
                                      : in.copyShow.isEmpty() == false && keyOf(in.copyShow) == keyOf(shotShow);
    const LiveResume::Evaluation e = LiveResume::evaluate(in.snapshot, in.nowMs, closedAt, sameShow);
    d.why = e.reason;
    if (e.resumable && (in.hasCopy == false || sameShow))
    {
        d.kind = QStringLiteral("resume");
        d.offer = true;
        d.copySameShow = sameShow;
        // (w3fix: a previous version opens again as that version: openShow)
        if (e.untitled == false && e.showExists)
            d.preferShow = e.showPath.isEmpty() ? e.versionFile : e.showPath;
        return d;
    }
    // (a copy of another show: the unsaved work first, what played goes)
    if (e.resumable)
        d.why = QStringLiteral("what was playing was of another show than the recovery copy");
    d.kind = in.hasCopy ? QStringLiteral("copy") : QStringLiteral("notice");
    d.untitledLost = in.hasCopy == false && e.reason == QLatin1String("untitled");
    return d;
}

QJsonObject StartupState::withShowStop(const QJsonObject &snapshot, bool on)
{
    QJsonObject shot = snapshot;
    QJsonObject output = shot.value("output").toObject();
    output.insert("showStop", on);
    shot.insert("output", output);
    return shot;
}

QString StartupState::startupShow(const Decision &decision, const QString &recentFirst, const QString &heldBackFile,
                                  int safeStart)
{
    if (safeStart >= 1)
        return QString();
    const QString show = decision.preferShow.isEmpty() ? recentFirst : decision.preferShow;
    if (decision.heldBack && show.isEmpty() == false && keyOf(show) == keyOf(heldBackFile))
        return QString();
    return show;
}

bool StartupState::dmxUsbWants(const QVariantList &patches)
{
    for (const QVariant &value : patches)
    {
        const QVariantMap patch = value.toMap();
        if (patch.value(QStringLiteral("plugin")).toString() != QLatin1String(KDmxUsb) ||
            patch.value(QStringLiteral("patched")).toBool() == false)
            continue;
        if (patch.value(QStringLiteral("gone")).toBool() || patch.value(QStringLiteral("open")).toBool() == false)
            return true;
    }
    return false;
}

/*********************************************************************
 * The start
 *********************************************************************/

void StartupState::start(const SessionGuard::Previous &previous, const QString &liveFolder)
{
    m_started = true;
    m_previous = previous;
    m_end = SessionGuard::readEnd(previous);
    m_safeStart = SessionGuard::safeStart();
    m_afterFault = SessionGuard::afterFault();
    const QString live = liveFolder.isEmpty() ? LiveSnapshot::defaultFolder() : liveFolder;

    // the session log: how the one before ended
    const QString phase = phaseOf(previous);
    if (previous.unclean == false)
        qCInfo(lcDtc) << "last session: ended cleanly";
    else if (m_end.kind == QLatin1String("update"))
        qCInfo(lcDtc) << "last session: closed for an update";
    else if (m_end.kind == QLatin1String("windows"))
        qCInfo(lcDtc).noquote() << "last session: Windows ended it" + phase;
    else if (m_end.kind == QLatin1String("fault"))
        qCWarning(lcDtc).noquote() << "last session: ended by a fault" + phase + ": " + m_end.line;
    else
        qCWarning(lcDtc).noquote() << "last session: ended without being closed" + phase +
                                      " (a power cut, the Task Manager or Windows)" +
                                      (m_end.code.isEmpty() ? QString() : ", exit code " + m_end.code);
    if (m_afterFault)
        qCInfo(lcDtc) << "this session: started again by the guardian after a fault";
    if (m_safeStart == 1)
        qCWarning(lcDtc) << "safe start: the last show is not opened (the program closed twice in a row while starting)";
    else if (m_safeStart >= 2)
        qCWarning(lcDtc) << "safe start: neither the last show nor the fixtures of the user's folder"
                            " (the program closed three times in a row while starting)";

    // C: what was being brought back when it closed is not offered again:
    // aside, before the live snapshot reads its folder
    if (SessionGuard::snapshotGoesAside(previous, m_end))
    {
        const QStringList moved = SessionGuard::putSnapshotAside(live);
        m_snapshotAside = moved.isEmpty() == false;
        if (m_snapshotAside)
            qCInfo(lcDtc).noquote() << "start: what was playing put aside, not offered:" << QFileInfo(moved.first()).fileName();
    }
    // B: the recovery copy whose opening closed it: aside, never deleted.
    // (w2fix: only a recovery copy; a show of the user saved somewhere in
    // the data folder stays where it is)
    if (SessionGuard::copyGoesAside(previous, m_end))
    {
        const QString file = previous.openingFile;
        if (m_core->hasRecovery() && keyOf(m_core->pendingRecoveryFile()) == keyOf(file))
            m_copyAsidePath = m_core->keepRecoveryAside();
        else if (SessionGuard::isRecoveryCopyFile(file) && QFileInfo::exists(file))
            m_copyAsidePath = SessionGuard::putCopyAside(file);
        m_copyAside = m_copyAsidePath.isEmpty() == false;
        if (m_copyAside)
            qCInfo(lcDtc).noquote() << "start: the recovery copy it was opening put aside:"
                                    << QFileInfo(file).absoluteFilePath();
    }
    // (30 days, the 20 newest)
    const int copies = SessionGuard::pruneAside(SessionGuard::asideCopiesFolder());
    const int shots = SessionGuard::pruneAside(live + QStringLiteral("/apartadas"));
    if (copies + shots > 0)
        qCInfo(lcDtc, "start: %d recovery copies and %d snapshots put aside long ago deleted", copies, shots);
    // (Parte 2 · 3a, w3fix: the copy it was opening was of a version?)
    readOpeningOrigin();
    emit changed();
    refreshAsideCopies();
}

void StartupState::decide(const QJsonObject &snapshot)
{
    if (m_started == false)
        return;
    m_snapshot = snapshot;
    Input in;
    in.previous = m_previous;
    in.end = m_end;
    in.snapshot = snapshot;
    in.nowMs = SessionGuard::now();
    in.hasCopy = m_core->hasRecovery();
    in.copyShow = m_core->pendingRecoveryShow();
    in.copyVersion = m_core->pendingRecoveryVersion();
    in.openingCrashes = SessionGuard::openingCrashes();
    m_decision = decide(in);
    if (m_previous.unclean)
        qCInfo(lcDtc).noquote() << "start: " + m_decision.kind + " (" + m_decision.why + ")" +
                                   (m_decision.heldBack ? "; " + QFileInfo(m_previous.openingFile).absoluteFilePath() +
                                                          " not opened by itself"
                                                        : QString());
    emit changed();
}

QString StartupState::startupShow(const QString &recentFirst) const
{
    if (m_started == false)
        return recentFirst;
    return startupShow(m_decision, recentFirst, m_previous.openingFile, m_safeStart);
}

void StartupState::afterStartupShow()
{
    if (m_started == false)
        return;
    LiveResume *resume = m_core->liveResume();
    LiveSnapshot *live = m_core->liveSnapshot();
    const qint64 closedAt = m_end.lastAt.isValid() ? m_end.lastAt.toMSecsSinceEpoch() : -1;
    // the show stop, by itself when it closed less than 10 minutes ago on
    // this show (inside the resuming marker). (w2fix: as it was when it
    // closed: for a snapshot the session before held, that session's)
    if (m_decision.restoreShowStop && resume != nullptr)
        resume->restoreShowStop(withShowStop(m_snapshot, m_decision.showStopOn), closedAt);
    bool offered = false;
    if (m_decision.offer && resume != nullptr)
    {
        m_copyWithOffer = m_decision.copySameShow && m_core->hasRecovery();
        // (a snapshot held by the session before: as old as it is)
        offered = resume->offer(m_snapshot, m_decision.heldSnapshot ? -1 : closedAt, m_decision.copySameShow);
        if (offered == false)
        {
            m_copyWithOffer = false;
            m_decision.offer = false;
            m_decision.kind = m_core->hasRecovery() ? QStringLiteral("copy") : QStringLiteral("notice");
        }
    }
    // (nothing offered: the snapshot of the crash may be written over)
    if (offered == false && live != nullptr)
        live->setHeld(false);
    if (m_decision.rescans)
        scheduleRescans();
    m_pending = m_decision.kind != QLatin1String("none") || m_safeStart > 0;
    emit changed();
}

void StartupState::simulate(const SessionGuard::End &end, const QJsonObject &snapshot)
{
    m_started = true;
    m_previous = SessionGuard::previous();
    m_end = end;
    m_safeStart = SessionGuard::safeStart();
    m_afterFault = false;
    // (nothing is moved: as if it had been)
    m_snapshotAside = SessionGuard::snapshotGoesAside(m_previous, m_end);
    m_copyAside = SessionGuard::copyGoesAside(m_previous, m_end);
    readOpeningOrigin();
    decide(m_snapshotAside ? QJsonObject() : snapshot);
}

/*********************************************************************
 * During the session
 *********************************************************************/

void StartupState::openingStarted(const QString &file, const QString &show)
{
    m_openingTimer->stop();
    // (a recovery copy, one put aside: w2fix, never a show of the user saved
    // somewhere in the data folder)
    SessionGuard::setOpening(file, show, SessionGuard::isRecoveryCopyFile(file));
}

void StartupState::openingEnded(bool opened)
{
    if (opened)
    {
        m_openingTimer->start(m_openingHoldMs);
        return;
    }
    m_openingTimer->stop();
    SessionGuard::clearOpening();
}

void StartupState::clearOpening()
{
    m_openingTimer->stop();
    SessionGuard::clearOpening();
}

void StartupState::showSaved(const QString &path)
{
    const int removed = SessionGuard::removeAsideCopiesOf(path);
    if (removed > 0)
    {
        qCInfo(lcDtc, "saved: %d recovery copies of this show put aside deleted", removed);
        refreshAsideCopies();
    }
}

QDateTime StartupState::closedAt() const
{
    const qint64 log = m_end.lastAt.isValid() ? m_end.lastAt.toMSecsSinceEpoch() : 0;
    const qint64 ms = qMax(log, m_snapshot.value("takenAt").toInteger());
    return ms > 0 ? QDateTime::fromMSecsSinceEpoch(ms) : QDateTime();
}

QString StartupState::showTitle() const
{
    // (Parte 2 · 3a, w3fix: «EDC (versión …)» for a previous version open)
    const QString title = LiveResume::titleOf(m_snapshot);
    if (title.isEmpty() == false)
        return title;
    return m_previous.unclean && m_previous.opening ? openingTitle() : QString();
}

QString StartupState::openingTitle() const
{
    if (m_previous.opening == false)
        return QString();
    if (m_previous.openingShow.isEmpty() == false)
        return QFileInfo(m_previous.openingShow).completeBaseName();
    // (Parte 2 · 3a, w3fix) a previous version: «EDC (versión …)», by its
    // name; the untitled copy of one: what its file beside it said (read at
    // the start, where the copy is now: never the disk here)
    if (m_previous.openingCopy)
        return m_openingOrigin.isValid() ? ShowVersions::title(m_openingOrigin.show, m_openingOrigin.time)
                                         : DtcCore::tr("Untitled show");
    QString show;
    QDateTime time;
    if (ShowVersions::isVersionFile(m_previous.openingFile, &show, &time))
        return ShowVersions::title(show, time);
    return QFileInfo(m_previous.openingFile).completeBaseName();
}

void StartupState::readOpeningOrigin()
{
    m_openingOrigin = ShowVersions::Origin();
    if (m_previous.opening && m_previous.openingCopy && m_previous.openingShow.isEmpty())
        m_openingOrigin = ShowVersions::readRecoverySidecar(m_copyAsidePath.isEmpty() ? m_previous.openingFile
                                                                                       : m_copyAsidePath);
}

QString StartupState::logsFolder() const
{
    const QString log = SessionLog::fileName();
    return log.isEmpty() ? QDir(SessionGuard::dataFolder()).filePath(QStringLiteral("logs"))
                         : QFileInfo(log).absolutePath();
}

bool StartupState::restartAfterFault() const
{
    return QSettings().value(QLatin1String(KRestartOption), true).toBool();
}

void StartupState::setRestartAfterFault(bool on)
{
    if (on == restartAfterFault())
        return;
    QSettings settings;
    settings.setValue(QLatin1String(KRestartOption), on);
    settings.sync();
    qCInfo(lcDtc, "option: open the program again after a fault %s", on ? "on" : "off");
    emit restartAfterFaultChanged();
}

QVariantList StartupState::asideCopies() const
{
    return m_asideCopies;
}

void StartupState::refreshAsideCopies()
{
    const QVariantList copies = SessionGuard::asideCopies();
    if (copies == m_asideCopies)
        return;
    m_asideCopies = copies;
    emit asideCopiesChanged();
}

void StartupState::dismiss()
{
    if (m_pending == false)
        return;
    m_pending = false;
    emit changed();
}

bool StartupState::openAnyway()
{
    if (m_previous.opening == false || m_previous.openingFile.isEmpty())
        return false;
    // (a copy put aside: from where it is now)
    if (m_previous.openingCopy)
        return openAsideCopy(m_copyAsidePath.isEmpty() ? m_previous.openingFile : m_copyAsidePath);
    // (w2fix: whole paths in the log: the report takes them out whole)
    qCInfo(lcDtc).noquote() << "start: opened anyway:" << QFileInfo(m_previous.openingFile).absoluteFilePath();
    const bool opened = m_core->openShow(QUrl::fromLocalFile(m_previous.openingFile));
    if (opened && m_decision.heldBack)
    {
        m_decision.heldBack = false;
        emit changed();
    }
    return opened;
}

bool StartupState::openAsideCopy(const QString &file)
{
    if (file.isEmpty() || QFileInfo::exists(file) == false)
        return false;
    QString show;
    QFile names(file + QStringLiteral(".path"));
    if (names.open(QIODevice::ReadOnly))
        show = QString::fromUtf8(names.readAll());
    // the copy as the show it was (Save writes its file), with its changes
    if (m_core->loadShow(file, show) == false)
        return false;
    m_core->doc()->setModified();
    qCInfo(lcDtc).noquote() << "recovery copy put aside opened:" << QFileInfo(file).absoluteFilePath();
    return true;
}

/* (w2c) a copy put aside: a file of autosave/apartadas, never another one */
static bool asideCopy(const QString &file)
{
    return file.isEmpty() == false && isUnder(file, SessionGuard::asideCopiesFolder()) && QFileInfo::exists(file);
}

bool StartupState::openAsideCopyUntitled(const QString &file)
{
    if (asideCopy(file) == false)
        return false;
    QString show;
    QFile names(file + QStringLiteral(".path"));
    if (names.open(QIODevice::ReadOnly))
        show = QString::fromUtf8(names.readAll());
    // (from the folder of its show: its sounds, videos and pictures)
    if (m_core->loadShow(file, show) == false)
        return false;
    // untitled, with its changes: nothing writes over its show by mistake
    m_core->setFileName(QString());
    m_core->doc()->setModified();
    qCInfo(lcDtc).noquote() << "recovery copy put aside opened as an untitled show:" << QFileInfo(file).absoluteFilePath();
    return true;
}

bool StartupState::discardAsideCopy(const QString &file)
{
    if (asideCopy(file) == false)
        return false;
    const bool removed = QFile::remove(file);
    QFile::remove(file + QStringLiteral(".path"));
    // (Parte 2 · 3a: and the file that says it is of a version open)
    QFile::remove(ShowVersions::recoverySidecar(file));
    qCInfo(lcDtc).noquote() << (removed ? "recovery copy put aside deleted, as asked:" : "recovery copy put aside could not be deleted:")
                            << QFileInfo(file).absoluteFilePath();
    refreshAsideCopies();
    return removed;
}

bool StartupState::openSavedShow()
{
    const QString show = m_previous.openingShow;
    if (show.isEmpty() || QFileInfo::exists(show) == false)
        return false;
    return m_core->openShow(QUrl::fromLocalFile(show));
}

void StartupState::setRescansForTest(const QList<int> &delays, const std::function<bool()> &wants,
                                     const std::function<void()> &rescan)
{
    m_rescanDelays = delays;
    m_rescanWants = wants;
    m_rescan = rescan;
}

void StartupState::slotOfferChanged()
{
    LiveResume *resume = m_core->liveResume();
    if (m_copyWithOffer == false || resume == nullptr)
        return;
    // (still asked: the dialog)
    if (resume->offered() && resume->barShown() == false)
        return;
    m_copyWithOffer = false;
    // «Volver» or «Ahora no» without the copy, or the offer ended: the copy
    // goes aside, never deleted
    if (m_core->hasRecovery())
        putPendingCopyAside(resume->offered() ? "not now, without it" : "the offer ended without it");
}

void StartupState::putPendingCopyAside(const char *why)
{
    if (m_core->keepRecoveryAside().isEmpty() == false)
    {
        qCInfo(lcDtc, "recovery copy put aside (%s)", why);
        refreshAsideCopies();
    }
}

bool StartupState::dmxUsbWaiting() const
{
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    QVariantList patches;
    for (quint32 u = 0; u < io->universesCount(); u++)
    {
        for (int i = 0; i < io->outputPatchesCount(u); i++)
        {
            OutputPatch *patch = io->outputPatch(u, i);
            if (patch == nullptr)
                continue;
            patches.append(QVariantMap({ { QStringLiteral("plugin"), patch->pluginName() },
                                         { QStringLiteral("patched"), patch->isPatched() },
                                         { QStringLiteral("gone"), patch->lineGone() },
                                         { QStringLiteral("open"), patch->isOpen() } }));
        }
    }
    return dmxUsbWants(patches);
}

void StartupState::scheduleRescans()
{
    // the dying program may have held a DMX USB interface a moment longer:
    // looked for again while one of its outputs waits or isn't open
    for (const int ms : std::as_const(m_rescanDelays))
    {
        QTimer::singleShot(ms, this, [this, ms]() {
            const bool wants = m_rescanWants ? m_rescanWants() : dmxUsbWaiting();
            if (wants == false)
                return;
            qCInfo(lcDtc, "after an unclean end: the DMX USB interfaces looked for again (%d s)", ms / 1000);
            if (m_rescan)
                m_rescan();
            else
                m_core->io()->refresh();
        });
    }
}
