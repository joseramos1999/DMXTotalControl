/*
  DMX Total Control
  setupcheck.cpp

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

#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>

#include <algorithm>
#include <climits>

#include "setupcheck.h"
#include "sessionlog.h"
#include "dtccore.h"
#include "iomanager.h"
#include "patchmanager.h"
#include "controlmapper.h"
#include "zonemanager.h"
#include "fixturelibrary.h"
#include "gdtfshare.h"
#include "showfixtures.h"
#include "powerguard.h"
#include "appsettings.h"
#include "inputoutputmap.h"
#include "ioplugincache.h"
#include "outputpatch.h"
#include "inputpatch.h"
#include "qlcioplugin.h"
#include "doc.h"

/** A run this long after the last change it looks at (ms) */
static const int KLiveDelayMs = 500;
/** The network cards while the panel is open (ms) */
static const int KNetworkIntervalMs = 10000;
/** A reading of the cards that ends this long after the settle time still
 *  makes the notice of the opening (ms) */
static const int KLateNoticeMs = 2000;
/** The plugin of the DMX USB interfaces */
static const char *KDmxUsbPlugin = "DMX USB";

/** The folder of the example shows of the tests (empty: the program's) */
static QString s_examplesFolder;

/** A folder as one key (case aside on Windows) */
static QString folderKey(const QString &path)
{
    const QString key = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
#ifdef Q_OS_WIN
    return key.toCaseFolded();
#else
    return key;
#endif
}

static qint64 nowMs()
{
    return QDateTime::currentMSecsSinceEpoch();
}

SetupCheck::SetupCheck(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
    , m_hidden(new HiddenProblems(this))
{
    m_pool.setMaxThreadCount(1);
    m_liveTimer.setSingleShot(true);
    m_liveTimer.setInterval(KLiveDelayMs);
    // (never the lines of a plugin from here: the devices as last read)
    connect(&m_liveTimer, &QTimer::timeout, this, [this]() { runNow(false); });
    m_settleTimer.setSingleShot(true);
    connect(&m_settleTimer, &QTimer::timeout, this, &SetupCheck::settle);
    m_networkTimer.setInterval(KNetworkIntervalMs);
    connect(&m_networkTimer, &QTimer::timeout, this, [this]() {
        // (only when the watcher reads nothing by itself: then no address is
        // waited for, and a reading lists the lines of no plugin. While it
        // watches, its own timer reads every 3 s)
        NetworkWatcher *watcher = m_core->io() != nullptr ? m_core->io()->network() : nullptr;
        if (m_hasTestSnapshot == false && watcher != nullptr && watcher->isWatching() == false)
            watcher->checkNow();
    });
    connect(m_hidden, &HiddenProblems::changed, this, [this]() {
        refilter();
        updateNotice();
    });

    // what it looks at: a run 500 ms after it changes
    if (PatchManager *patch = core->patch())
    {
        connect(patch, &PatchManager::fixturesChanged, this, &SetupCheck::schedule);
        connect(patch, &PatchManager::groupsChanged, this, &SetupCheck::schedule);
        connect(patch, &PatchManager::stageSizeChanged, this, &SetupCheck::schedule);
    }
    if (IOManager *io = core->io())
    {
        connect(io, &IOManager::universesChanged, this, &SetupCheck::schedule);
        connect(io, &IOManager::outputsChanged, this, &SetupCheck::schedule);
        if (NetworkWatcher *watcher = io->network())
            connect(watcher, &NetworkWatcher::changed, this, [this]() {
                noteEnvironment();
                schedule();
            });
    }
    if (ControlMapper *mapper = core->mapping())
    {
        // (the devices are read again on the next run that may read them)
        connect(mapper, &ControlMapper::devicesChanged, this, [this]() {
            m_devicesStale = true;
            schedule();
        });
        connect(mapper, &ControlMapper::mappingsChanged, this, &SetupCheck::schedule);
    }
    if (ZoneManager *zones = core->zones())
    {
        connect(zones, &ZoneManager::countChanged, this, &SetupCheck::schedule);
        connect(zones, &QAbstractItemModel::modelReset, this, &SetupCheck::schedule);
        connect(zones, &QAbstractItemModel::dataChanged, this, &SetupCheck::schedule);
    }
    connect(core, &DtcCore::functionsChanged, this, &SetupCheck::schedule);
    connect(core, &DtcCore::missingFilesChanged, this, [this]() {
        m_missingFiles = m_core->missingFiles();
        m_filesCheckedAt = QDateTime::currentDateTime();
        schedule();
    });
    if (core->showFixtures() != nullptr)
        connect(core->showFixtures(), &ShowFixtures::reportChanged, this, &SetupCheck::schedule);
    if (core->library() != nullptr && core->library()->share() != nullptr)
    {
        connect(core->library()->share(), &GdtfShare::updatesChanged, this, &SetupCheck::schedule);
        connect(core->library()->share(), &GdtfShare::listChanged, this, &SetupCheck::schedule);
    }
    // a device plugged in or out: the environment changed (what was hidden
    // for now shows again). (The engine: by its name)
    if (core->doc() != nullptr)
        connect(core->doc()->inputOutputMap(), SIGNAL(pluginConfigurationChanged(QString,bool)),
                this, SLOT(slotPluginConfigurationChanged(QString)));
    // back from sleep: the same
    if (core->power() != nullptr)
        connect(core->power(), &PowerGuard::resumed, this, [this]() {
            if (m_hidden->isEmpty() == false)
                qCInfo(lcDtc) << "setup check: back from sleep, the problems hidden for now show again";
            m_hidden->clear();
        });
    if (core->settings() != nullptr)
        connect(core->settings(), &AppSettings::checkOnOpenChanged, this, [this]() {
            if (m_core->settings()->checkOnOpen() == false && m_notice == Notice::Shown)
            {
                m_notice = Notice::Done;
                setOpenNotice(false);
            }
        });
}

SetupCheck::~SetupCheck()
{
    m_liveTimer.stop();
    m_settleTimer.stop();
    m_networkTimer.stop();
    // (a reading of the files still running posts to this object)
    m_pool.waitForDone();
}

/*********************************************************************
 * What is shown
 *********************************************************************/

QVariantList SetupCheck::problems() const
{
    return m_visible;
}

QVariantList SetupCheck::ignoredProblems() const
{
    return m_ignoredList;
}

QVariantList SetupCheck::hiddenProblems() const
{
    return m_hiddenList;
}

int SetupCheck::graveCount() const
{
    return m_grave;
}

int SetupCheck::warningCount() const
{
    return m_warning;
}

int SetupCheck::infoCount() const
{
    return m_info;
}

QDateTime SetupCheck::checkedAt() const
{
    return m_checkedAt;
}

QVariantMap SetupCheck::looked() const
{
    return m_looked;
}

bool SetupCheck::openNotice() const
{
    return m_openNotice;
}

QString SetupCheck::openSummary() const
{
    return m_openSummary;
}

QString SetupCheck::openToast() const
{
    return m_openToast;
}

QString SetupCheck::openNoticeKey() const
{
    return m_openNoticeKey;
}

bool SetupCheck::held() const
{
    return m_held;
}

void SetupCheck::setHeld(bool held)
{
    if (held == m_held)
        return;
    m_held = held;
    emit heldChanged();
    // (let go: the settle time, if it passed meanwhile, now)
    if (held == false)
        scheduleSettle();
}

bool SetupCheck::panelOpen() const
{
    return m_panelOpen;
}

void SetupCheck::setPanelOpen(bool open)
{
    if (open == m_panelOpen)
        return;
    m_panelOpen = open;
    if (open)
    {
        m_networkTimer.start();
        readNetworkAgain();
    }
    else
    {
        m_networkTimer.stop();
    }
    emit panelOpenChanged();
}

QString SetupCheck::lastError() const
{
    return m_lastError;
}

QList<SetupProblem> SetupCheck::allProblems() const
{
    return m_all;
}

HiddenProblems *SetupCheck::hidden() const
{
    return m_hidden;
}

bool SetupCheck::isSilenced(const QString &key) const
{
    return m_hidden->isHidden(key) || (SetupProbes::isContentKind(SetupProbes::kindOf(key)) && m_ignored.contains(key));
}

QStringList SetupCheck::ignoredKeys() const
{
    QStringList keys(m_ignored.cbegin(), m_ignored.cend());
    std::sort(keys.begin(), keys.end());
    return keys;
}

/*********************************************************************
 * Runs
 *********************************************************************/

void SetupCheck::schedule()
{
    // (at most every 500 ms while things keep changing)
    if (m_liveTimer.isActive() == false)
        m_liveTimer.start();
}

void SetupCheck::run(bool network)
{
    if (network)
    {
        readNetworkAgain();
        recheckFiles();
    }
    runNow(true);
}

NetworkWatcher::Snapshot SetupCheck::snapshot() const
{
    if (m_hasTestSnapshot)
        return m_testSnapshot;
    const NetworkWatcher *watcher = m_core->io() != nullptr ? m_core->io()->network() : nullptr;
    return watcher != nullptr && watcher->hasSnapshot() ? watcher->snapshot() : NetworkWatcher::Snapshot();
}

QList<SetupProblem> SetupCheck::probe() const
{
    QList<SetupProblem> list;
    Doc *doc = m_core->doc();
    if (doc == nullptr)
        return list;
    InputOutputMap *io = doc->inputOutputMap();
    ControlMapper *mapper = m_core->mapping();
    PatchManager *patch = m_core->patch();
    const NetworkWatcher *watcher = m_core->io() != nullptr ? m_core->io()->network() : nullptr;
    const NetworkWatcher::Snapshot cards = snapshot();

    // the environment: outputs, network, controllers (the probes of the
    // pilot; here also the outputs the show asked for, the devices of the
    // mappings read on demand and the input requests, $io)
    list += SetupProbes::outputs(doc, SetupProbes::requestedOutputs(io), cards, watcher);
    list += SetupProbes::network(doc, cards, SetupProbes::mappingsPerDevice(mapper), watcher);
    QList<SetupControllerState> states = SetupProbes::controllerStates(mapper, io, &m_devices);
    // (w6fix: the lines of the plugins never read yet, only the devices that
    // were enabled are known to be there: one of the mappings that isn't
    // enabled may be there or not, unsaid until they are read)
    if (m_devicesRead == false)
        states.erase(std::remove_if(states.begin(), states.end(), [](const SetupControllerState &state) {
                         return state.state == QLatin1String("absent");
                     }), states.end());
    list += SetupProbes::controllers(states, io);
    // the fixtures of the file, its files
    list += SetupProbes::notLoaded(doc);
    list += SetupProbes::standIns(doc);
    list += SetupProbes::files(m_missingFiles, m_filesCheckedAt);
    // its content
    list += SetupProbes::plan(patch, doc);
    list += SetupProbes::autoPlaced(m_autoPlaced, doc);
    list += SetupProbes::follow(patch, doc);
    list += SetupProbes::misread(doc);
    list += SetupProbes::names(doc, m_core->zones());
    list += SetupProbes::mappings(mapper);
    const GdtfShare *share = m_core->library() != nullptr ? m_core->library()->share() : nullptr;
    if (share != nullptr)
        list += SetupProbes::gdtf(share->updates(), share->listDate(), doc);
    list += SetupProbes::importStandIns(patch, doc);
    SetupProbes::sort(list);
    return list;
}

QSet<QString> SetupCheck::contentKeysNow() const
{
    QSet<QString> keys;
    Doc *doc = m_core->doc();
    if (doc == nullptr)
        return keys;
    PatchManager *patch = m_core->patch();
    QList<SetupProblem> list = SetupProbes::plan(patch, doc);
    list += SetupProbes::follow(patch, doc);
    list += SetupProbes::misread(doc);
    list += SetupProbes::names(doc, m_core->zones());
    list += SetupProbes::mappings(m_core->mapping());
    const GdtfShare *share = m_core->library() != nullptr ? m_core->library()->share() : nullptr;
    if (share != nullptr)
        list += SetupProbes::gdtf(share->updates(), share->listDate(), doc);
    list += SetupProbes::importStandIns(patch, doc);
    for (const SetupProblem &problem : std::as_const(list))
        keys.insert(problem.key);
    return keys;
}

void SetupCheck::runNow(bool devices)
{
    m_liveTimer.stop();
    Doc *doc = m_core->doc();
    if (doc == nullptr)
        return;
    // (a show loading or going: once it is there)
    if (doc->isClearingOrLoading() || (m_core->patch() != nullptr && m_core->patch()->loading()))
    {
        m_liveTimer.start();
        return;
    }
    if (devices && m_core->mapping() != nullptr)
        readDevices();
    m_all = probe();
    m_checkedAt = QDateTime::currentDateTime();
    refilter();
    updateNotice();
}

void SetupCheck::readDevices()
{
    ControlMapper *mapper = m_core->mapping();
    Doc *doc = m_core->doc();
    m_devicesStale = false;
    if (mapper == nullptr || doc == nullptr)
        return;
    // (w6fix) ControlMapper::devices() lists the lines of every input plugin
    // (each Art-Net, sACN or OSC listing reads every network card): only
    // when a device of the mappings isn't enabled, the one case it tells
    // («connected but not enabled» or «not connected»). Else the devices
    // enabled are there (their patches say it, no plugin asked): one
    // disabled a moment later is «not enabled»
    const QList<SetupControllerState> enabled = SetupProbes::controllerStates(mapper, doc->inputOutputMap());
    QSet<QString> keys;
    for (const SetupControllerState &state : enabled)
        keys.insert(state.key);
    const QHash<QString, int> mapped = SetupProbes::mappingsPerDevice(mapper);
    bool needed = false;
    for (auto it = mapped.constBegin(); it != mapped.constEnd() && needed == false; ++it)
        needed = keys.contains(it.key()) == false;
    if (needed)
    {
        m_devices = mapper->devices();
        m_devicesRead = true;
        return;
    }
    QSet<QString> listed;
    for (const QVariant &v : std::as_const(m_devices))
        listed.insert(v.toMap().value("key").toString());
    for (const SetupControllerState &state : enabled)
    {
        if (state.state != QLatin1String("gone") && listed.contains(state.key) == false)
            m_devices.append(QVariantMap({ { "key", state.key } }));
    }
}

void SetupCheck::refilter()
{
    QVariantList visible, ignored, hidden;
    int grave = 0, warning = 0, info = 0;
    for (const SetupProblem &problem : std::as_const(m_all))
    {
        if (problem.ignorable && m_ignored.contains(problem.key))
        {
            // (w6fix: never «mark it as fine» under «Marcados como correctos»)
            QVariantMap map = problem.toMap();
            if (problem.fineDetail.isEmpty() == false)
                map.insert("detail", problem.fineDetail);
            ignored.append(map);
            continue;
        }
        if (m_hidden->isHidden(problem.key))
        {
            hidden.append(problem.toMap());
            continue;
        }
        visible.append(problem.toMap());
        if (problem.severity == SetupProblem::Grave)
            grave++;
        else if (problem.severity == SetupProblem::Warning)
            warning++;
        else
            info++;
    }

    // what it looked at («Todo en orden»: not «everything works»)
    QVariantMap looked;
    Doc *doc = m_core->doc();
    if (doc != nullptr)
    {
        InputOutputMap *io = doc->inputOutputMap();
        int universes = 0, controllers = 0;
        for (quint32 u = 0; u < io->universesCount(); u++)
        {
            bool out = false;
            for (int i = 0; i < io->outputPatchesCount(u); i++)
            {
                const OutputPatch *patch = io->outputPatch(u, i);
                out = out || (patch != nullptr && patch->isPatched() && patch->lineGone() == false && patch->isOpen());
            }
            universes += out ? 1 : 0;
            const InputPatch *input = io->inputPatch(u);
            if (input != nullptr && input->plugin() != nullptr && input->isPatched() && input->lineGone() == false &&
                input->isOpen())
                controllers++;
        }
        looked.insert("fixtures", int(doc->fixtures().count()));
        looked.insert("universes", universes);
        looked.insert("controllers", controllers);
        looked.insert("missingFiles", int(m_missingFiles.size()));
    }

    const bool same = visible == m_visible && ignored == m_ignoredList && hidden == m_hiddenList && grave == m_grave &&
                      warning == m_warning && info == m_info && looked == m_looked;
    m_visible = visible;
    m_ignoredList = ignored;
    m_hiddenList = hidden;
    m_grave = grave;
    m_warning = warning;
    m_info = info;
    m_looked = looked;
    // (the time of the list, «revisado a las 21:14»: told when its minute changes)
    const QString minute = m_checkedAt.isValid() ? m_checkedAt.toString(QStringLiteral("yyyyMMddHHmm")) : QString();
    if (same && m_toldMinute == minute)
        return;
    m_toldMinute = minute;
    emit changed();
}

/*********************************************************************
 * The notice of the opening
 *********************************************************************/

namespace
{

/** The grave problems shown, the stand-ins first */
QList<SetupProblem> graveShown(const QList<SetupProblem> &all, const HiddenProblems *hidden, const QSet<QString> &ignored)
{
    QList<SetupProblem> standIns, others;
    for (const SetupProblem &problem : all)
    {
        if (problem.severity != SetupProblem::Grave || hidden->isHidden(problem.key) ||
            (problem.ignorable && ignored.contains(problem.key)))
            continue;
        (problem.kind == QLatin1String(SetupProbes::FixturesStandIn) ? standIns : others).append(problem);
    }
    return standIns + others;
}

} // namespace

void SetupCheck::setOpenNotice(bool on)
{
    QString summary, toast, key;
    if (on)
    {
        const QList<SetupProblem> grave = graveShown(m_all, m_hidden, m_ignored);
        const int count = int(grave.size());
        const QString show = m_core->showTitle();
        QStringList parts({ tr("At the opening of %1: %n serious problem(s)", "", count).arg(show) });
        for (int i = 0; i < count && i < 2; i++)
            parts.append(grave.at(i).title);
        summary = parts.join(QStringLiteral(" · "));
        if (count > 2)
            summary += ' ' + SetupProbes::tr("and %n more", "", count - 2);
        toast = tr("At the opening of %1: %n serious problem(s) · check it in Patch", "", count).arg(show);
        key = QStringLiteral("check:%1").arg(m_generation);
    }
    if (on == m_openNotice && summary == m_openSummary && toast == m_openToast && key == m_openNoticeKey)
        return;
    m_openNotice = on;
    m_openSummary = summary;
    m_openToast = toast;
    m_openNoticeKey = key;
    emit openNoticeChanged();
}

void SetupCheck::updateNotice()
{
    const bool grave = graveShown(m_all, m_hidden, m_ignored).isEmpty() == false;
    if (m_notice == Notice::Shown)
    {
        // (it goes by itself when no grave problem is left)
        if (grave == false)
        {
            m_notice = Notice::Done;
            setOpenNotice(false);
            qCInfo(lcDtc) << "setup check: no grave problem left, the notice of the opening went";
            return;
        }
        setOpenNotice(true);
    }
    else if (m_notice == Notice::Done && m_noticeWanted && grave && nowMs() < m_lateUntilMs)
    {
        // (a reading that came just after the settle time)
        m_notice = Notice::Shown;
        setOpenNotice(true);
    }
}

void SetupCheck::scheduleSettle()
{
    if (m_notice != Notice::Waiting || m_windowReady == false)
        return;
    const qint64 at = qMax(m_loadedAtMs, m_windowReadyAtMs) + m_settleMs;
    m_settleTimer.start(int(qBound(qint64(0), at - nowMs(), qint64(INT_MAX))));
}

void SetupCheck::settle()
{
    if (m_notice != Notice::Waiting)
        return;
    // (the dialogs of the start first: setHeld(false) comes back here)
    if (m_held)
        return;
    Doc *doc = m_core->doc();
    if (doc == nullptr || doc->isClearingOrLoading())
    {
        m_settleTimer.start(100);
        return;
    }
    // everything again, the network cards read again. (w6fix: the devices of
    // the mappings only when they changed since the run of the opening,
    // which read them 3 s ago: the show may be playing already)
    readNetworkAgain();
    runNow(m_devicesStale);

    const QList<SetupProblem> grave = graveShown(m_all, m_hidden, m_ignored);
    // the session log: what the opening found (keys and counts)
    QStringList graveKeys, warningKeys;
    int infos = 0;
    for (const SetupProblem &problem : std::as_const(m_all))
    {
        if (problem.severity == SetupProblem::Grave)
            graveKeys.append(problem.key);
        else if (problem.severity == SetupProblem::Warning)
            warningKeys.append(problem.key);
        else
            infos++;
    }
    qCInfo(lcDtc).noquote() << QStringLiteral("setup check at the opening: %1 grave, %2 warning(s), %3 information%4%5")
                               .arg(graveKeys.size()).arg(warningKeys.size()).arg(infos)
                               .arg(graveKeys.isEmpty() ? QString() : QStringLiteral("; grave: ") + graveKeys.join(QStringLiteral(", ")))
                               .arg(warningKeys.isEmpty() ? QString() : QStringLiteral("; warnings: ") + warningKeys.join(QStringLiteral(", ")));

    m_lateUntilMs = nowMs() + KLateNoticeMs;
    if (m_noticeWanted && grave.isEmpty() == false)
    {
        m_notice = Notice::Shown;
        setOpenNotice(true);
    }
    else
    {
        m_notice = Notice::Done;
    }
    // (Parte 2 · 5: the health pilot, what was missing at the opening)
    emit settled();
}

void SetupCheck::dismissNotice()
{
    if (m_notice == Notice::Shown)
        qCInfo(lcDtc) << "setup check: the notice of the opening closed";
    if (m_notice == Notice::Shown || m_notice == Notice::Waiting)
        m_notice = Notice::Done;
    m_lateUntilMs = 0;
    setOpenNotice(false);
}

/*********************************************************************
 * The show
 *********************************************************************/

void SetupCheck::setExamplesFolderForTest(const QString &folder)
{
    s_examplesFolder = folder;
}

bool SetupCheck::isExampleShow(const QString &path)
{
    if (path.isEmpty())
        return false;
    const QString folder = s_examplesFolder.isEmpty()
            ? QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("Examples"))
            : s_examplesFolder;
    return folderKey(QFileInfo(path).absolutePath()) == folderKey(folder);
}

void SetupCheck::afterLoad(const QList<quint32> &autoPlaced, const QString &path)
{
    m_generation++;
    m_autoPlaced = autoPlaced;
    m_missingFiles = m_core->missingFiles();
    m_filesCheckedAt = QDateTime::currentDateTime();
    m_devicesStale = true;
    // (an example show: the user is learning, it has no outputs)
    m_noticeWanted = m_core->settings() != nullptr && m_core->settings()->checkOnOpen() && isExampleShow(path) == false;
    m_notice = Notice::Waiting;
    m_lateUntilMs = 0;
    m_loadedAtMs = nowMs();
    setOpenNotice(false);
    // the environment it opened in (what is hidden for now goes with it)
    readEnvironmentLines();
    noteEnvironment();
    // (queued: the first frame of the show isn't delayed)
    const int generation = m_generation;
    QTimer::singleShot(0, this, [this, generation]() {
        if (generation == m_generation)
            runNow(true);
    });
    scheduleSettle();
}

void SetupCheck::clear()
{
    m_generation++;
    m_liveTimer.stop();
    m_settleTimer.stop();
    m_all.clear();
    m_ignored.clear();
    m_autoPlaced.clear();
    m_missingFiles.clear();
    m_filesCheckedAt = QDateTime();
    m_checkedAt = QDateTime();
    m_notice = Notice::None;
    m_noticeWanted = false;
    m_lateUntilMs = 0;
    m_lastError.clear();
    setOpenNotice(false);
    // (the show goes: what was hidden in it too. w6fix: told, as when the
    // environment changes: the health pilot may follow HiddenProblems::
    // changed(). Its own slot runs again here: refilter() and
    // updateNotice(), the notice none now)
    m_hidden->clear();
    refilter();
}

void SetupCheck::windowReady()
{
    if (m_windowReady)
        return;
    m_windowReady = true;
    m_windowReadyAtMs = nowMs();
    scheduleSettle();
}

void SetupCheck::setSettleMs(int ms)
{
    m_settleMs = qMax(0, ms);
    if (m_settleTimer.isActive())
        scheduleSettle();
}

int SetupCheck::settleMs() const
{
    return m_settleMs;
}

void SetupCheck::setNetworkSnapshot(const NetworkWatcher::Snapshot &snapshot)
{
    m_testSnapshot = snapshot;
    m_hasTestSnapshot = snapshot.isEmpty() == false;
    noteEnvironment();
    schedule();
}

void SetupCheck::setNetworkIntervalForTest(int ms)
{
    m_networkTimer.setInterval(ms);
}

/*********************************************************************
 * Marks
 *********************************************************************/

bool SetupCheck::ignore(const QString &key)
{
    // (what depends on this computer is never marked for good)
    if (SetupProbes::isContentKind(SetupProbes::kindOf(key)) == false)
        return false;
    if (m_ignored.contains(key))
        return true;
    m_ignored.insert(key);
    if (m_core->doc() != nullptr)
        m_core->doc()->setModified();
    qCInfo(lcDtc).noquote() << "setup check: marked as fine:" << key;
    refilter();
    updateNotice();
    return true;
}

void SetupCheck::unignore(const QString &key)
{
    if (m_ignored.remove(key) == false)
        return;
    if (m_core->doc() != nullptr)
        m_core->doc()->setModified();
    qCInfo(lcDtc).noquote() << "setup check: warned again:" << key;
    refilter();
    updateNotice();
}

void SetupCheck::hideForNow(const QString &key)
{
    if (key.isEmpty() || m_hidden->isHidden(key))
        return;
    qCInfo(lcDtc).noquote() << "setup check: hidden for now:" << key;
    m_hidden->hide(key);
}

void SetupCheck::unhide(const QString &key)
{
    if (m_hidden->isHidden(key) == false)
        return;
    qCInfo(lcDtc).noquote() << "setup check: shown again:" << key;
    m_hidden->unhide(key);
}

bool SetupCheck::growStageToFixtures()
{
    QString error;
    const bool done = m_core->patch() != nullptr && m_core->patch()->growStageToFixtures(&error);
    if (error != m_lastError)
    {
        m_lastError = error;
        emit lastErrorChanged();
    }
    if (done)
        schedule();
    return done;
}

void SetupCheck::checkGdtfNow()
{
    // asked: GDTF-Share's list, signing in if needed (nothing of the show is sent)
    if (m_core->library() != nullptr && m_core->library()->share() != nullptr)
        m_core->library()->share()->refresh(true);
}

void SetupCheck::saveXML(QXmlStreamWriter *writer) const
{
    if (writer == nullptr || m_ignored.isEmpty())
        return;
    // those of a kind looked at that no longer match go; those of a kind
    // that couldn't be looked at (GDTF-Share without a list) stay
    const QSet<QString> now = contentKeysNow();
    const GdtfShare *share = m_core->library() != nullptr ? m_core->library()->share() : nullptr;
    const bool gdtfKnown = share != nullptr && share->listDate().isValid();
    QStringList keys;
    for (const QString &key : m_ignored)
    {
        const bool looked = SetupProbes::kindOf(key) != QLatin1String(SetupProbes::GdtfNewer) || gdtfKnown;
        if (looked == false || now.contains(key))
            keys.append(key);
    }
    if (keys.isEmpty())
        return;
    std::sort(keys.begin(), keys.end());
    writer->writeStartElement(KXMLDTCSetupCheck);
    for (const QString &key : std::as_const(keys))
    {
        writer->writeStartElement(QStringLiteral("Ignored"));
        writer->writeAttribute(QStringLiteral("Key"), key);
        writer->writeEndElement();
    }
    writer->writeEndElement();
}

void SetupCheck::loadXML(QXmlStreamReader &reader)
{
    while (reader.readNextStartElement())
    {
        if (reader.name() == QLatin1String("Ignored"))
        {
            const QString key = reader.attributes().value(QStringLiteral("Key")).toString();
            if (SetupProbes::isContentKind(SetupProbes::kindOf(key)))
                m_ignored.insert(key);
        }
        reader.skipCurrentElement();
    }
}

/*********************************************************************
 * This computer
 *********************************************************************/

void SetupCheck::readNetworkAgain()
{
    if (m_hasTestSnapshot)
        return;
    NetworkWatcher *watcher = m_core->io() != nullptr ? m_core->io()->network() : nullptr;
    // (asked: a reading in its worker; the result comes as changed())
    if (watcher != nullptr)
        watcher->checkNow();
}

void SetupCheck::recheckFiles()
{
    if (m_filesChecking)
        return;
    const QStringList paths = m_core->showFilePaths();
    const int generation = m_generation;
    m_filesChecking = true;
    // (a folder of the network may be slow: off the GUI thread)
    m_pool.start([this, paths, generation]() {
        QStringList missing;
        for (const QString &path : paths)
        {
            if (QFileInfo::exists(path) == false)
                missing.append(path);
        }
        QMetaObject::invokeMethod(this, [this, missing, generation]() {
            m_filesChecking = false;
            if (generation != m_generation)
                return;
            m_core->setMissingFiles(missing);
            m_missingFiles = missing;
            m_filesCheckedAt = QDateTime::currentDateTime();
            schedule();
        }, Qt::QueuedConnection);
    });
}

void SetupCheck::readEnvironmentLines()
{
    // the DMX USB and MIDI lines (read when they change, never on a timer)
    QStringList lines;
    Doc *doc = m_core->doc();
    if (doc == nullptr)
        return;
    for (QLCIOPlugin *plugin : doc->ioPluginCache()->plugins())
    {
        const QString name = plugin->name();
        if (name != QLatin1String(KDmxUsbPlugin) && name.contains(QLatin1String("MIDI"), Qt::CaseInsensitive) == false)
            continue;
        QStringList own = plugin->outputs();
        for (const QString &line : plugin->inputs())
        {
            if (own.contains(line) == false)
                own.append(line);
        }
        for (const QString &line : std::as_const(own))
            lines.append(name + '|' + line);
    }
    m_environmentLines = lines;
}

void SetupCheck::noteEnvironment()
{
    const QString before = m_hidden->isEmpty() ? QString() : m_hidden->keys().join(',');
    m_hidden->setEnvironment(HiddenProblems::environmentSignature(snapshot(), m_environmentLines));
    if (before.isEmpty() == false && m_hidden->isEmpty())
        qCInfo(lcDtc) << "setup check: the network or the devices changed, the problems hidden for now show again";
}

void SetupCheck::slotPluginConfigurationChanged(const QString &plugin)
{
    if (plugin == QLatin1String(KDmxUsbPlugin) || plugin.contains(QLatin1String("MIDI"), Qt::CaseInsensitive))
    {
        readEnvironmentLines();
        noteEnvironment();
    }
    schedule();
}
