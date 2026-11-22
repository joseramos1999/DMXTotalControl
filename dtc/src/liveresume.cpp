/*
  DMX Total Control
  liveresume.cpp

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
#include <QScopeGuard>
#include <QMouseEvent>
#include <QTabletEvent>
#include <QJsonArray>
#include <QFileInfo>
#include <QThread>
#include <QTimer>
#include <QEvent>
#include <QDir>
#include <QUrl>

#include "liveresume.h"
#include "livesnapshot.h"
#include "liverecall.h"
#include "playbackmanager.h"
#include "safetymanager.h"
#include "controlmapper.h"
#include "patchmanager.h"
#include "drivecontrol.h"
#include "showsurface.h"
#include "zonemanager.h"
#include "livemixer.h"
#include "sessionlog.h"
#include "startupstate.h"
#include "dtccore.h"
#include "zone.h"

#include "inputoutputmap.h"
#include "showfunction.h"
#include "fixturegroup.h"
#include "mastertimer.h"
#include "efxfixture.h"
#include "collection.h"
#include "chaserstep.h"
#include "rgbmatrix.h"
#include "sequence.h"
#include "function.h"
#include "curvefx.h"
#include "fxscene.h"
#include "cuelist.h"
#include "chaser.h"
#include "scene.h"
#include "track.h"
#include "show.h"
#include "efx.h"
#include "doc.h"

namespace
{

/** A file as one key, however its path is written (as DtcCore keeps them) */
QString showKeyOf(const QString &path)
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

/** When the program closed: the snapshot's time, or a later one (the last
 *  line of the session log) */
qint64 closedOf(const QJsonObject &snapshot, qint64 closedAtMs)
{
    return qMax(snapshot.value("takenAt").toInteger(), closedAtMs);
}

/** The event that checks, once a computer event was delivered, what it started */
const QEvent::Type kHandCheck = QEvent::Type(QEvent::registerEventType());

/** The events of a hand on the computer (w2fix: a drag too, with a button
 *  held or a finger down: a fader starts its scene while it moves; never a
 *  pointer that only passes over) */
bool handEvent(QEvent *event)
{
    switch (event->type())
    {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseButtonDblClick:
        case QEvent::KeyPress:
        case QEvent::KeyRelease:
        case QEvent::Shortcut:
        case QEvent::TouchBegin:
        case QEvent::TouchUpdate:
        case QEvent::TouchEnd:
        case QEvent::Wheel:
        case QEvent::TabletPress:
        case QEvent::TabletRelease:
            return true;
        case QEvent::MouseMove:
            return static_cast<QMouseEvent *>(event)->buttons() != Qt::NoButton;
        case QEvent::TabletMove:
        {
            const QTabletEvent *pen = static_cast<QTabletEvent *>(event);
            return pen->buttons() != Qt::NoButton || pen->pressure() > 0.0;
        }
        default:
            return false;
    }
}

/** "a, b and c" */
QString joined(const QStringList &parts)
{
    if (parts.isEmpty())
        return QString();
    QString head = parts.first();
    for (int i = 1; i < parts.count() - 1; i++)
        head = LiveResume::tr("%1, %2").arg(head, parts.at(i));
    return parts.count() == 1 ? head : LiveRecall::tr("%1 and %2").arg(head, parts.last());
}

/** «4 scenes, 1 cuelist» */
QStringList functionParts(int scenes, int cuelists)
{
    QStringList parts;
    if (scenes > 0)
        parts.append(LiveRecall::tr("%n scene(s)", "", scenes));
    if (cuelists > 0)
        parts.append(LiveRecall::tr("%n cuelist(s)", "", cuelists));
    return parts;
}

/** Every fixture $f gives a value to, and what it plays inside it */
void collectFixtures(Doc *doc, Function *f, QSet<quint32> &fixtures, QSet<quint32> &seen)
{
    if (f == nullptr || seen.contains(f->id()))
        return;
    seen.insert(f->id());

    if (Collection *rack = qobject_cast<Collection *>(f))
    {
        for (const quint32 member : rack->functions())
            collectFixtures(doc, doc->function(member), fixtures, seen);
    }
    else if (Sequence *sequence = qobject_cast<Sequence *>(f))
    {
        for (const ChaserStep &step : sequence->steps())
            for (const SceneValue &value : step.values)
                fixtures.insert(value.fxi);
    }
    else if (Chaser *chaser = qobject_cast<Chaser *>(f))
    {
        for (const ChaserStep &step : chaser->steps())
            collectFixtures(doc, doc->function(step.fid), fixtures, seen);
    }
    else if (Scene *scene = qobject_cast<Scene *>(f))
    {
        for (const SceneValue &value : scene->values())
            fixtures.insert(value.fxi);
    }
    else if (FXScene *fx = qobject_cast<FXScene *>(f))
    {
        for (const quint32 id : fx->fixtures())
            fixtures.insert(id);
    }
    else if (Cuelist *cuelist = qobject_cast<Cuelist *>(f))
    {
        for (const Cuelist::Cue &cue : cuelist->cues())
        {
            for (auto it = cue.values.cbegin(); it != cue.values.cend(); ++it)
                fixtures.insert(it.key().first);
            for (const FXScene::Layer &layer : cue.fx)
                for (const quint32 id : layer.fixtures)
                    fixtures.insert(id);
        }
    }
    else if (EFX *efx = qobject_cast<EFX *>(f))
    {
        for (EFXFixture *ef : efx->fixtures())
            fixtures.insert(ef->head().fxi);
    }
    else if (RGBMatrix *matrix = qobject_cast<RGBMatrix *>(f))
    {
        if (FixtureGroup *group = doc->fixtureGroup(matrix->fixtureGroup()))
            for (const quint32 id : group->fixtureList())
                fixtures.insert(id);
    }
    else if (CurveFX *curve = qobject_cast<CurveFX *>(f))
    {
        for (const quint32 id : curve->fixtures())
            fixtures.insert(id);
    }
    else if (Show *show = qobject_cast<Show *>(f))
    {
        for (Track *track : show->tracks())
            for (ShowFunction *block : track->showFunctions())
                collectFixtures(doc, doc->function(block->functionID()), fixtures, seen);
        collectFixtures(doc, doc->function(show->staticScene()), fixtures, seen);
    }
}

/** A sound or a video played on its own: it would start its track again */
bool isMedia(const Function *f)
{
    return f->type() == Function::AudioType || f->type() == Function::VideoType;
}

/** The cue of a cuelist the snapshot names: its uid, when that cue still has
 *  its number; else the cue with that number; else -1 (where it starts) */
int cueIndexOf(Cuelist *cl, const QJsonObject &entry)
{
    const quint32 uid = quint32(entry.value("cueUid").toInteger());
    const QString number = entry.value("cueNumber").toString();
    const int index = cl->indexOfUid(uid);
    if (index >= 0 && (number.isEmpty() || Cuelist::numberToString(cl->cueAt(index).number) == number))
        return index;
    const int wanted = number.isEmpty() ? -1 : Cuelist::parseNumber(number);
    for (int i = 0; wanted >= 0 && i < cl->cueCount(); i++)
    {
        if (cl->cueAt(i).number == wanted)
            return i;
    }
    return number.isEmpty() ? index : -1;
}

} // namespace

/*********************************************************************
 * A snapshot read at the start
 *********************************************************************/

LiveResume::Evaluation LiveResume::evaluate(const QJsonObject &snapshot, qint64 nowMs, qint64 closedAtMs, bool hasCopy)
{
    Evaluation e;
    if (snapshot.isEmpty())
    {
        e.reason = QStringLiteral("none");
        return e;
    }
    if (snapshot.value("format").toInt() != LiveSnapshot::kFormat)
    {
        e.reason = QStringLiteral("format");
        return e;
    }
    e.showPath = snapshot.value("show").toObject().value("path").toString();
    // (Parte 2 · 3a, w3fix: a previous version open is a file, untitled)
    e.versionFile = e.showPath.isEmpty() ? versionOf(snapshot) : QString();
    e.untitled = e.showPath.isEmpty() && e.versionFile.isEmpty();
    e.showExists = e.untitled == false && QFileInfo::exists(e.showPath.isEmpty() ? e.versionFile : e.showPath);
    // (a clock put back meanwhile: it closed just now)
    e.ageMs = qMax(qint64(0), nowMs - closedOf(snapshot, closedAtMs));
    e.playsSomething = LiveSnapshot::playsSomething(snapshot);
    e.showStopWasOn = snapshot.value("output").toObject().value("showStop").toBool();
    e.showFileChanged = fileChanged(snapshot);

    if (e.playsSomething == false)
        e.reason = QStringLiteral("nothing");
    else if (e.ageMs > kMaxAgeMs)
        e.reason = QStringLiteral("tooOld");
    else if (e.untitled && hasCopy == false)
        e.reason = QStringLiteral("untitled");
    else if (e.untitled == false && e.showExists == false && hasCopy == false)
        e.reason = QStringLiteral("missing");
    else
    {
        e.resumable = true;
        e.reason = QStringLiteral("resumable");
    }
    return e;
}

bool LiveResume::sameShow(const QJsonObject &snapshot, const QString &path)
{
    const QString shown = snapshot.value("show").toObject().value("path").toString();
    return shown.isEmpty() == false && path.isEmpty() == false && showKeyOf(shown) == showKeyOf(path);
}

bool LiveResume::fileChanged(const QJsonObject &snapshot)
{
    const QJsonObject show = snapshot.value("show").toObject();
    const QString path = show.value("path").toString();
    if (path.isEmpty())
        return false;
    const QFileInfo info(path);
    if (info.exists() == false)
        return true;
    const qint64 size = show.value("fileSize").toInteger(-1);
    const qint64 modified = show.value("fileModified").toInteger(-1);
    // (not known: as it was)
    if (size < 0 || modified < 0)
        return false;
    return info.size() != size || info.lastModified().toMSecsSinceEpoch() != modified;
}

bool LiveResume::showStopReturns(const QJsonObject &snapshot, qint64 nowMs, qint64 closedAtMs)
{
    if (snapshot.value("format").toInt() != LiveSnapshot::kFormat ||
        snapshot.value("output").toObject().value("showStop").toBool() == false)
        return false;
    return qMax(qint64(0), nowMs - closedOf(snapshot, closedAtMs)) < kShowStopMaxAgeMs;
}

QString LiveResume::describe(const QJsonObject &snapshot)
{
    int scenes = 0, cuelists = 0;
    for (const QJsonValue &group : snapshot.value("zones").toObject().value("groups").toArray())
    {
        scenes += int(group.toObject().value("scenes").toArray().count());
        cuelists += int(group.toObject().value("cuelists").toArray().count());
    }
    scenes += int(snapshot.value("functions").toArray().count());
    scenes += int(snapshot.value("surface").toObject().value("held").toArray().count());
    cuelists += int(snapshot.value("cuelists").toArray().count());

    QStringList parts = functionParts(scenes, cuelists);
    if (snapshot.value("mixer").toArray().isEmpty() == false)
        parts.append(tr("the mixer"));
    const QJsonObject output = snapshot.value("output").toObject();
    const int grandMaster = output.value("grandMaster").toInt(255);
    if (grandMaster < 255)
        parts.append(tr("the grand master at %1 %").arg(qRound(qMax(0, grandMaster) * 100.0 / 255.0)));
    QString text = joined(parts);
    if (output.value("blackout").toBool() && text.isEmpty() == false)
        text = tr("%1, with Blackout on").arg(text);
    return text;
}

/*********************************************************************
 * The offer
 *********************************************************************/

LiveResume::LiveResume(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
    , m_offerTimer(new QTimer(this))
    , m_watch(new QTimer(this))
{
    m_offerTimer->setSingleShot(true);
    connect(m_offerTimer, &QTimer::timeout, this, [this]() { end(QStringLiteral("timeout")); });
    m_watch->setInterval(1000);
    connect(m_watch, &QTimer::timeout, this, &LiveResume::slotWatch);
    // another show opened or a new one: what played was of the one before
    connect(m_core->doc(), SIGNAL(cleared()), this, SLOT(slotDocCleared()));
}

LiveResume::~LiveResume()
{
    m_offerTimer->stop();
    m_watch->stop();
    if (QCoreApplication *app = QCoreApplication::instance())
        app->removeEventFilter(this);
}

qint64 LiveResume::now() const
{
    return m_clock ? m_clock() : QDateTime::currentMSecsSinceEpoch();
}

QString LiveResume::showTitle() const
{
    return titleOf(m_snapshot);
}

QString LiveResume::titleOf(const QJsonObject &snapshot)
{
    const QString path = showPathOf(snapshot);
    if (path.isEmpty() == false)
        return QFileInfo(path).completeBaseName();
    // (w3fix) «EDC (versión 2026-11-20 18.40)», from its name (no disk)
    const QString version = versionOf(snapshot);
    if (version.isEmpty())
        return QString();
    QString show;
    QDateTime time;
    if (ShowVersions::isVersionFile(version, &show, &time))
        return ShowVersions::title(show, time);
    return QFileInfo(version).completeBaseName();
}

bool LiveResume::isOpen(const QJsonObject &snapshot) const
{
    const QString version = versionOf(snapshot);
    if (version.isEmpty() == false && showPathOf(snapshot).isEmpty())
        return m_core->isVersion() && m_core->fileName().isEmpty() &&
               showKeyOf(m_core->versionFile()) == showKeyOf(version);
    return sameShow(snapshot, m_core->fileName());
}

QDateTime LiveResume::closedAt() const
{
    return m_closedAt > 0 ? QDateTime::fromMSecsSinceEpoch(m_closedAt) : QDateTime();
}

bool LiveResume::wasArmed() const
{
    return m_snapshot.value("output").toObject().value("armed").toBool();
}

bool LiveResume::hasProtected() const
{
    return m_snapshot.value("show").toObject().value("protectedCount").toInt() > 0;
}

bool LiveResume::hasParks() const
{
    return m_snapshot.value("show").toObject().value("parks").toInt() > 0;
}

void LiveResume::setUseCopy(bool use)
{
    if (use == m_useCopy)
        return;
    m_useCopy = use;
    emit offerChanged();
}

bool LiveResume::offer(const QJsonObject &snapshot, qint64 closedAtMs, bool hasCopy)
{
    if (m_offered)
        end(QStringLiteral("replaced"));
    LiveSnapshot *live = m_core->liveSnapshot();
    const Evaluation e = evaluate(snapshot, now(), closedAtMs, hasCopy);
    if (e.resumable == false)
    {
        qCInfo(lcDtc).noquote() << "crash offer: none (" + e.reason + ")";
        // (the snapshot of the crash may be written over)
        if (live != nullptr)
            live->setHeld(false);
        return false;
    }

    m_snapshot = snapshot;
    m_closedAt = closedOf(snapshot, closedAtMs);
    m_offered = true;
    m_barShown = false;
    m_useCopy = true;
    m_copySerial = -1;
    m_askedAt = -1;
    m_endReason.clear();
    m_showFileChanged = e.showFileChanged;
    m_summary = describe(snapshot);
    // (what it offers stays on the disk until it ends)
    if (live != nullptr)
        live->setHeld(true);
    if (QCoreApplication *app = QCoreApplication::instance())
        app->installEventFilter(this);
    m_offerTimer->start(m_offerMs);
    m_watched = ownPlaying();
    m_watch->start();
    qCInfo(lcDtc, "crash offer: made, closed %lld s ago%s%s", qint64(e.ageMs / 1000),
           e.showFileChanged ? ", the show file changed since" : "", hasCopy ? ", with a recovery copy" : "");
    emit offerChanged();
    return true;
}

bool LiveResume::restoreShowStop(const QJsonObject &snapshot, qint64 closedAtMs)
{
    SafetyManager *safety = m_core->safety();
    if (safety == nullptr || showStopReturns(snapshot, now(), closedAtMs) == false)
        return false;
    // (w3fix: a previous version open then, open again now, too)
    if (isOpen(snapshot) == false)
    {
        qCInfo(lcDtc) << "show stop: on when the program closed, not back: another show is open";
        return false;
    }
    if (safety->showStop())
        return false;
    // (inside the marker: a crash while it comes back doesn't bring it again)
    beginResuming();
    safety->setShowStop(true);
    m_showStopRestored = true;
    qCInfo(lcDtc) << "show stop: back by itself (on when the program closed, less than 10 minutes ago)";
    endResumingLater();
    emit offerChanged();
    return true;
}

void LiveResume::end(const QString &reason)
{
    if (m_offered == false)
        return;
    m_offered = false;
    m_barShown = false;
    m_endReason = reason;
    m_askedAt = -1;
    m_offerTimer->stop();
    m_watch->stop();
    m_watched.clear();
    m_computerBefore.clear();
    if (QCoreApplication *app = QCoreApplication::instance())
        app->removeEventFilter(this);
    // (the writer goes on: what plays now is the new snapshot)
    if (LiveSnapshot *live = m_core->liveSnapshot())
        live->setHeld(false);
    qCInfo(lcDtc).noquote() << "crash offer: ended (" + reason + ")";
    emit offerChanged();
    emit ended(reason);
}

void LiveResume::decline()
{
    end(QStringLiteral("declined"));
}

void LiveResume::notNow()
{
    if (m_offered == false)
        return;
    // the copy decision now: recovered (the offer stays: opened by it)
    if (m_useCopy && m_core->hasRecovery())
    {
        m_opening++;
        const auto opened = qScopeGuard([this]() { m_opening--; });
        if (m_core->recoverShow() == false)
            emit message(tr("The recovery copy could not be opened: %1").arg(m_core->lastError()), true);
        // (w2fix: the show open is the snapshot's now, also an untitled one;
        // the doc was cleared inside: its serial is the new one)
        else
            m_copySerial = m_showSerial;
    }
    m_barShown = true;
    qCInfo(lcDtc) << "crash offer: not now, the bar stays";
    emit offerChanged();
}

bool LiveResume::recallOrResume()
{
    // (what Stop all stopped is newer than what played before the close)
    if (LiveRecall *recall = m_core->recall())
    {
        if (recall->available())
            return recall->recall();
    }
    if (m_offered == false)
        return false;
    // (w2fix: a press that comes as the question appears was meant for
    // what was there before)
    if (m_askedAt >= 0 && now() - m_askedAt < kAskedGuardMs)
    {
        qCInfo(lcDtc) << "crash offer: a press within 500 ms of the question, not an answer";
        return false;
    }
    return resume();
}

void LiveResume::markAsked()
{
    if (m_offered)
        m_askedAt = now();
}

bool LiveResume::otherShowOpen() const
{
    if (m_offered == false)
        return false;
    // (the copy of its show opened by this offer: its show, untitled or not;
    // w3fix: the previous version it had open, open again)
    return m_copySerial != m_showSerial && isOpen(m_snapshot) == false;
}

bool LiveResume::replacesOpenShow() const
{
    if (m_offered == false)
        return false;
    return (m_useCopy && m_core->hasRecovery()) || otherShowOpen();
}

QSet<quint32> LiveResume::ownPlaying() const
{
    QSet<quint32> ids;
    for (Function *f : m_core->doc()->functions())
    {
        if (f->stopped() == false && f->isVisible() && DtcCore::playsOnItsOwn(f))
            ids.insert(f->id());
    }
    return ids;
}

Function *LiveResume::resolve(const QJsonObject &entry) const
{
    Doc *doc = m_core->doc();
    const quint32 fid = quint32(entry.value("fid").toInteger());
    const QString type = entry.value("type").toString();
    const QString name = entry.value("name").toString();
    // (IDs are given again after deletions: its type and name too)
    Function *f = doc->function(fid);
    if (f != nullptr && Function::typeToString(f->type()) == type && f->name() == name)
        return f;
    Function *found = nullptr;
    int count = 0;
    for (Function *other : doc->functions())
    {
        if (other->isVisible() && Function::typeToString(other->type()) == type && other->name() == name)
        {
            found = other;
            count++;
        }
    }
    return count == 1 ? found : nullptr;
}

bool LiveResume::effectOnly(Function *f) const
{
    PatchManager *patch = m_core->patch();
    if (f == nullptr || patch == nullptr)
        return false;
    QSet<quint32> fixtures, seen;
    collectFixtures(m_core->doc(), f, fixtures, seen);
    if (fixtures.isEmpty())
        return false;
    for (const quint32 id : std::as_const(fixtures))
    {
        if (patch->isProtected(id) == false)
            return false;
    }
    return true;
}

bool LiveResume::resume(bool changesAnswered)
{
    if (m_offered == false)
        return false;
    // (w2fix) the show open has changes and another one would replace it:
    // the window asks «¿Guardar cambios?» first (and comes back with
    // $changesAnswered); the pad, the SHOW button and the phone can't ask:
    // nothing happens, the offer stands
    if (changesAnswered == false && m_core->modified() && replacesOpenShow())
    {
        qCInfo(lcDtc) << "crash offer: stands, the show open has changes that weren't saved";
        emit message(tr("Save or discard the changes of “%1” before going back to what was playing")
                         .arg(m_core->showTitle()), true);
        return false;
    }
    const QJsonObject shot = m_snapshot;
    const qint64 at = now();
    beginResuming();
    qCInfo(lcDtc) << "crash offer: back to what was playing";

    // 0. its show: the recovery copy (its changes), else its file when
    // another show is open (the shows opened here end nothing)
    {
        m_opening++;
        const auto opened = qScopeGuard([this]() { m_opening--; });
        // (w3fix: a previous version is opened again as that version)
        const QString path = reopenPathOf(shot);
        bool loaded = false;
        if (m_useCopy && m_core->hasRecovery())
        {
            if (m_core->recoverShow() == false)
            {
                qCWarning(lcDtc) << "crash offer: the recovery copy could not be opened";
                emit message(tr("The recovery copy could not be opened: %1").arg(m_core->lastError()), true);
                endResumingLater();
                return false;
            }
            loaded = true;
        }
        // (w2fix: the copy of its show opened by «Ahora no» is its show, an
        // untitled one too)
        else if (otherShowOpen())
        {
            const QString title = path.isEmpty() ? DtcCore::tr("Untitled show") : titleOf(shot);
            if (path.isEmpty() || QFileInfo::exists(path) == false || m_core->openShow(QUrl::fromLocalFile(path)) == false)
            {
                qCWarning(lcDtc) << "crash offer: its show is not there, nothing came back";
                emit message(tr("“%1” is not there: what was playing can't come back").arg(title), true);
                end(QStringLiteral("missing"));
                endResumingLater();
                return false;
            }
            loaded = true;
        }
        // (w2fix) opened: the opening marker goes, the resuming one covers
        // what comes now. A crash while it all comes back must not put the
        // copy aside as one that crashed while opening: it is offered again
        if (loaded && m_core->startup() != nullptr)
            m_core->startup()->clearOpening();
    }

    Doc *doc = m_core->doc();
    ZoneManager *zones = m_core->zones();
    PlaybackManager *playbacks = m_core->playbacks();
    ShowSurface *surface = m_core->surface();
    SafetyManager *safety = m_core->safety();
    LiveMixer *mixer = m_core->mixer();

    // 1. the special effects never come back armed (they can't be armed at
    // the start; the snapshot's «armed» is never read): out before anything
    if (safety != nullptr && safety->armed())
    {
        safety->disarm(QStringLiteral("recall"));
        safety->flush();
    }

    // 2. at once, before anything starts
    const QJsonObject output = shot.value("output").toObject();
    if (output.value("blackout").toBool())
        m_core->setBlackout(true);
    if (output.contains("grandMaster"))
        m_core->setGrandMaster(output.value("grandMaster").toInt(255));
    if (output.value("showStop").toBool() && safety != nullptr && safety->showStop() == false)
        safety->setShowStop(true);
    const QJsonObject rhythm = shot.value("rhythm").toObject();
    const qreal bpm = rhythm.value("bpm").toDouble();
    if (bpm >= 20.0 && bpm <= 300.0 && qFuzzyCompare(bpm, m_core->exactBpm()) == false)
    {
        doc->inputOutputMap()->setBpm(bpm);
        doc->setModified();
    }
    if (rhythm.contains("buttons"))
        m_core->setPressMode(rhythm.value("buttons").toString());
    if (DriveControl *drive = m_core->drive())
    {
        if (rhythm.contains("pulse") && drive->pulseEnabled() != rhythm.value("pulse").toBool())
            drive->setPulseEnabled(rhythm.value("pulse").toBool());
    }
    const QJsonObject pbs = shot.value("playbacks").toObject();
    const qreal cueSpeed = pbs.value("cueSpeed").toDouble(1.0);
    if (cueSpeed >= 0.1 && cueSpeed <= 10.0)
        playbacks->setCueSpeed(cueSpeed);
    const int pbPage = pbs.value("page").toInt(-1);
    if (pbPage >= 0 && pbPage < playbacks->pageCount())
        playbacks->setCurrentPage(pbPage);
    const QJsonObject live = shot.value("surface").toObject();
    const int showPage = live.value("page").toInt(-1);
    if (showPage >= 0 && showPage < surface->pageCount())
        surface->setCurrentPage(showPage);
    // the groups by their ID and name (a group renamed since isn't the one)
    auto zoneOf = [zones](const QJsonObject &group) -> Zone * {
        Zone *zone = zones->zoneById(quint32(group.value("id").toInteger()));
        return zone != nullptr && zone->name() == group.value("name").toString() ? zone : nullptr;
    };
    const QJsonArray groups = shot.value("zones").toObject().value("groups").toArray();
    for (const QJsonValue &value : groups)
    {
        if (Zone *zone = zoneOf(value.toObject()))
            zone->setMaster(value.toObject().value("master").toDouble(1.0));
    }
    for (const QJsonValue &value : live.value("sceneDimmers").toArray())
    {
        if (Function *f = resolve(value.toObject()))
            surface->setSceneDimmer(f->id(), value.toObject().value("dimmer").toDouble(1.0));
    }
    QList<QPair<int, qreal>> speeds;
    for (const QJsonValue &value : live.value("moveSpeeds").toArray())
        speeds.append({ value.toObject().value("group").toInt(-1), value.toObject().value("level").toDouble(0.5) });
    surface->restoreMoveSpeeds(speeds);
    // the mixers by ID and group name, never a flash; Full and the strobe
    // after the fade (the light comes up first)
    QList<QJsonObject> mixers;
    for (const QJsonValue &value : shot.value("mixer").toArray())
    {
        const QJsonObject m = value.toObject();
        const int id = m.value("id").toInt(-2);
        if (id != -1 && (mixer->hasMixer(id) == false || mixer->mixerName(id) != m.value("name").toString()))
            continue;
        mixer->set(id, "dimmer", m.value("dimmer").toDouble(1.0));
        if (m.value("colour").toBool())
        {
            mixer->set(id, "hue", m.value("hue").toDouble());
            mixer->set(id, "saturation", m.value("saturation").toDouble(1.0));
        }
        mixer->set(id, "strobeHz", m.value("strobeHz").toDouble(8.0));
        if (m.value("blackout").toBool())
            mixer->set(id, "blackout", true);
        mixers.append(m);
    }

    // 3. what played, with a fade of 1 s, through the code of «Recuperar lo
    // que sonaba». Never: a function of special effects only, a sound or a
    // video on its own (inside a super scene they follow it), a flash
    int missing = 0, effects = 0, media = 0, over = 0;
    // (a super scene: where it would be, the time of the close counted; a
    // paused one where it was)
    const bool pauseAll = shot.value("zones").toObject().value("paused").toBool();
    auto startOf = [at, pauseAll](Function *f, const QJsonObject &entry, bool *done) -> quint32 {
        *done = false;
        Show *show = qobject_cast<Show *>(f);
        if (show == nullptr)
            return 0;
        qint64 start = 0;
        if (entry.contains("originMs"))
        {
            start = at - entry.value("originMs").toInteger();
        }
        else if (entry.contains("elapsedMs"))
        {
            start = entry.value("elapsedMs").toInteger();
            // (it is paused once it has faded in: started that much before,
            // it stops where it was; one paused in its first second stops at
            // about 1 s, since paused while fading in it would stay dim)
            if (entry.value("paused").toBool() || pauseAll)
                start -= qint64(kResumeFadeMs + 2 * MasterTimer::tick());
        }
        start = qMax(qint64(0), start);
        const qint64 total = show->endTime() > 0 ? qint64(show->endTime()) : qint64(show->totalDuration());
        if (total > 0 && start >= total)
        {
            if (show->loop() == false)
            {
                *done = true;
                return 0;
            }
            start %= total;
        }
        return quint32(qMin(start, qint64(0x7fffffff)));
    };
    // what may come back of an entry (counted when it may not)
    auto usable = [&](Function *f) {
        if (f == nullptr)
            missing++;
        else if (effectOnly(f))
            effects++;
        else if (isMedia(f))
            media++;
        else
            return true;
        return false;
    };
    LiveRecall::Snapshot back;
    back.takenAt = at;
    back.reason = QStringLiteral("crash");
    for (const QJsonValue &value : groups)
    {
        const QJsonObject group = value.toObject();
        Zone *zone = zoneOf(group);
        const QJsonArray scenes = group.value("scenes").toArray();
        const QJsonArray lists = group.value("cuelists").toArray();
        if (zone == nullptr)
        {
            missing += int(scenes.count() + lists.count());
            continue;
        }
        for (const QJsonValue &v : scenes)
        {
            const QJsonObject entry = v.toObject();
            Function *f = resolve(entry);
            if (f != nullptr && zone->functionIDs().contains(f->id()) == false)
                f = nullptr;
            if (usable(f) == false)
                continue;
            bool done = false;
            const quint32 startMs = startOf(f, entry, &done);
            if (done)
            {
                over++;
                continue;
            }
            // its live controls, before it starts
            for (const QString &key : { QStringLiteral("dimmer"), QStringLiteral("speed"), QStringLiteral("phase"),
                                        QStringLiteral("size"), QStringLiteral("fadeSpeed") })
            {
                if (entry.contains(key))
                    zone->setOption(f->id(), key, entry.value(key).toVariant());
            }
            back.zoneScenes.append({ zone->id(), f->id(), entry.value("paused").toBool(), startMs });
        }
        for (const QJsonValue &v : lists)
        {
            const QJsonObject entry = v.toObject();
            Cuelist *cl = qobject_cast<Cuelist *>(resolve(entry));
            if (cl != nullptr && zone->functionIDs().contains(cl->id()) == false)
                cl = nullptr;
            if (usable(cl) == false)
                continue;
            back.cuelists.append({ cl->id(), quint32(entry.value("cueUid").toInteger()), entry.value("paused").toBool(),
                                   int(zone->id()), false, 1.0, cueIndexOf(cl, entry) });
        }
    }
    for (const QJsonValue &v : shot.value("functions").toArray())
    {
        const QJsonObject entry = v.toObject();
        Function *f = resolve(entry);
        if (usable(f) == false)
            continue;
        bool done = false;
        const quint32 startMs = startOf(f, entry, &done);
        if (done)
        {
            over++;
            continue;
        }
        const bool playback = entry.value("by").toString() == QLatin1String("playback");
        const qreal level = entry.value("level").toDouble(1.0);
        // (a playback at the level of its fader, never the full of a GO)
        if (playback)
            playbacks->restoreLevel(f->id(), level);
        back.functions.append({ f->id(), playback, level, entry.value("paused").toBool(), startMs });
    }
    for (const QJsonValue &v : shot.value("cuelists").toArray())
    {
        const QJsonObject entry = v.toObject();
        Cuelist *cl = qobject_cast<Cuelist *>(resolve(entry));
        if (usable(cl) == false)
            continue;
        const bool playback = entry.value("playback").toBool();
        const qreal level = entry.value("level").toDouble(1.0);
        if (playback)
            playbacks->restoreLevel(cl->id(), level);
        back.cuelists.append({ cl->id(), quint32(entry.value("cueUid").toInteger()), entry.value("paused").toBool(),
                               -1, playback, level, cueIndexOf(cl, entry) });
    }
    const LiveRecall::Report done = m_core->recall()->relaunch(back, kResumeFadeMs);

    // the scenes faders of the SHOW hold up: held again, at their level and
    // speed (only their fader at the bottom stops them)
    int held = 0;
    QList<QPointer<Function>> pausedHeld;
    for (const QJsonValue &v : live.value("held").toArray())
    {
        const QJsonObject entry = v.toObject();
        Function *f = resolve(entry);
        if (usable(f) == false)
            continue;
        const qreal level = entry.contains("level") ? entry.value("level").toDouble() : -1.0;
        if (surface->restoreHold(f->id(), level, entry.value("speed").toDouble(0.0), kResumeFadeMs) == false)
        {
            missing++;
            continue;
        }
        held++;
        if (entry.value("paused").toBool())
            pausedHeld.append(f);
    }
    // the timers go on: they counted while the program was down
    for (const QJsonValue &v : live.value("timers").toArray())
    {
        const QJsonObject timer = v.toObject();
        const bool running = timer.value("running").toBool();
        surface->restoreTimer(timer.value("section").toString(), running,
                              running ? at - timer.value("originMs").toInteger() : timer.value("elapsedMs").toInteger());
    }

    // 4. once it has faded in: the paused ones paused again, «Pausar todo»,
    // the mixers' Full and strobe. Not after a Stop all meanwhile (Esc during
    // the fade: w2fix, any one, also one that had nothing to keep, or a
    // second one at once), nor on another show
    const int stops = m_core->stopSerial();
    const int show = m_showSerial;
    QTimer::singleShot(int(kResumeFadeMs + 4 * MasterTimer::tick()), this,
                       [this, stops, show, pauseAll, pausedHeld, mixers]() {
        if (m_showSerial != show || m_core->stopSerial() != stops)
            return;
        for (const QPointer<Function> &f : pausedHeld)
        {
            if (f != nullptr && f->isRunning() && f->stopped() == false && f->isPaused() == false)
                f->setPause(true);
        }
        if (pauseAll)
            m_core->zones()->setPaused(true);
        for (const QJsonObject &m : mixers)
        {
            const int id = m.value("id").toInt();
            if (m.value("full").toBool())
                m_core->mixer()->set(id, "full", true);
            if (m.value("fullExclusive").toBool())
                m_core->mixer()->set(id, "fullExclusive", true);
            if (m.value("strobe").toBool())
                m_core->mixer()->set(id, "strobe", true);
        }
    });

    // 5. the controllers: their mode and every LED again
    m_core->mapping()->initControllers();

    // 6. what came back, and what not
    const int scenes = done.scenes + held;
    const QStringList backParts = functionParts(scenes, done.cuelists);
    if (backParts.isEmpty() == false)
        emit message(tr("Back: %1").arg(joined(backParts)), false);
    QStringList notBack;
    if (missing > 0)
        notBack.append(tr("%n scene(s) no longer in the show", "", missing));
    if (effects > 0)
        notBack.append(tr("%n special effects scene(s)", "", effects));
    if (media > 0)
        notBack.append(tr("%n sound(s) or video(s)", "", media));
    if (over > 0)
        notBack.append(tr("%n super scene(s) already over", "", over));
    if (notBack.isEmpty() == false)
        emit message(tr("Not back: %1").arg(joined(notBack)), false);
    qCInfo(lcDtc, "crash offer: back %d scene(s), %d cuelist(s); not back: %d no longer in the show, "
                  "%d of special effects only, %d sounds or videos, %d super scenes over",
           scenes, done.cuelists, missing, effects, media, over);
    emit resumed(scenes, done.cuelists, missing + effects + media + over);

    end(QStringLiteral("used"));
    endResumingLater();
    return true;
}

/*********************************************************************
 * What ends the offer
 *********************************************************************/

void LiveResume::slotDocCleared()
{
    m_showSerial++;
    if (m_offered && m_opening == 0)
        end(QStringLiteral("show"));
}

void LiveResume::slotWatch()
{
    if (m_offered == false)
        return;
    // (the mappings of OSC or DMX input, the timecode: no hand. Told once
    // for each start)
    const QSet<quint32> playing = ownPlaying();
    if ((playing - m_watched).isEmpty() == false && m_computerPending == false)
        qCInfo(lcDtc) << "crash offer: stands, something started by a mapping of OSC or DMX input or by the timecode";
    m_watched = playing;
}

void LiveResume::handStarted(const QSet<quint32> &before, int relaunches, const char *origin)
{
    if (m_offered == false || origin == nullptr)
        return;
    // (what came back by «Volver» or «Recuperar lo que sonaba» is no hand)
    if (m_core->recall() != nullptr && m_core->recall()->relaunches() != relaunches)
        return;
    if ((ownPlaying() - before).isEmpty())
        return;
    end(QStringLiteral("hand:") + QLatin1String(origin));
}

bool LiveResume::eventFilter(QObject *watched, QEvent *event)
{
    // (what it starts is seen once it was delivered: before anything else
    // queued runs, the check comes first)
    if (m_offered && m_computerPending == false && handEvent(event) &&
        QThread::currentThread() == thread())
    {
        m_computerPending = true;
        m_computerBefore = ownPlaying();
        m_computerRelaunches = m_core->recall() != nullptr ? m_core->recall()->relaunches() : 0;
        QCoreApplication::postEvent(this, new QEvent(kHandCheck), Qt::HighEventPriority);
    }
    return QObject::eventFilter(watched, event);
}

bool LiveResume::event(QEvent *event)
{
    if (event->type() == kHandCheck)
    {
        m_computerPending = false;
        const QSet<quint32> before = m_computerBefore;
        m_computerBefore.clear();
        handStarted(before, m_computerRelaunches, "computer");
        return true;
    }
    return QObject::event(event);
}

LiveResume::HandStart::HandStart(LiveResume *resume, const char *origin)
    : m_resume(resume)
    , m_origin(origin)
{
    if (resume == nullptr || origin == nullptr || resume->offered() == false)
        return;
    m_active = true;
    m_before = resume->ownPlaying();
    m_relaunches = resume->m_core->recall() != nullptr ? resume->m_core->recall()->relaunches() : 0;
}

LiveResume::HandStart::~HandStart()
{
    if (m_active && m_resume != nullptr)
        m_resume->handStarted(m_before, m_relaunches, m_origin);
}

/*********************************************************************
 * The resuming marker
 *********************************************************************/

void LiveResume::beginResuming()
{
    if (m_resumingCount++ == 0)
    {
        emit resumingStarted();
        emit resumingChanged();
    }
}

void LiveResume::endResumingLater()
{
    QTimer::singleShot(kResumingMarkerMs, this, [this]() {
        if (m_resumingCount > 0 && --m_resumingCount == 0)
        {
            emit resumingEnded();
            emit resumingChanged();
        }
    });
}
