/*
  DMX Total Control
  healthmonitor.cpp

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

#include <QDateTime>
#include <QFileInfo>
#include <QLocale>
#include <QDir>

#include <algorithm>
#include <cmath>

#include "healthmonitor.h"
#include "dtcpaths.h"
#include "sessionlog.h"
#include "crashfilter.h"
#include "dtccore.h"
#include "dmxinputs.h"
#include "iomanager.h"
#include "networkwatcher.h"
#include "controlmapper.h"
#include "powerguard.h"
#include "remoteserver.h"
#include "appsettings.h"
#include "livesnapshot.h"
#include "showversions.h"
#include "setupcheck.h"
#include "inputoutputmap.h"
#include "outputpatch.h"
#include "mastertimer.h"
#include "universe.h"
#include "doc.h"

/** The delays of the sources, ms (enter: the condition holds this long
 *  before it shows; leave: it is gone this long before it clears) */
static const int KOutputEnterMs = 1000;
static const int KNetworkEnterMs = 4000;
static const int KControllerEnterMs = 2000;
static const int KRemoteEnterMs = 10000;
/** The output not advancing: the ticks or a universe's frames still */
static const qint64 KStallMs = 2000;
/** Not judged: after the program starts, after the timer starts, after a
 *  plugin changed its lines (a hot plug holds the universes) */
static const qint64 KStartGraceMs = 5000;
static const qint64 KTimerGraceMs = 3000;
static const qint64 KReconfigureGraceMs = 3000;
/** The CPU: high for this long is a warning, low for this long clears it */
static const qint64 KCpuEnterMs = 6000;
static const qint64 KCpuLeaveMs = 10000;
/** A gap of the output this long is an error (in the last 5 s); the leave
 *  rule wants none above KQuietGapMs in the last 15 s */
static const qint64 KErrorGapMs = 500;
static const qint64 KQuietGapMs = 200;
/** A gap this long between two ticks: the computer slept */
static const qint64 KSleepGapMs = 30000;
/** Two looks of the pilot this far apart: it didn't look meanwhile */
static const qint64 KLookGapMs = 2500;

/** The model of a known controller (not private), empty else */
static QString controllerModel(const QString &name)
{
    const QString controller = ControlMapper::controllerOf(name);
    if (controller == QLatin1String("apcmini2"))
        return QStringLiteral("APC mini mk2");
    if (controller == QLatin1String("apcmini"))
        return QStringLiteral("APC mini");
    if (controller == QLatin1String("apc40mk2"))
        return QStringLiteral("APC40 mkII");
    if (controller == QLatin1String("smcpad"))
        return QStringLiteral("SMC-PAD");
    return QString();
}

/** "HH:mm" of $wallMs */
static QString clockText(qint64 wallMs, const char *format = "HH:mm")
{
    return wallMs < 0 ? QString() : QDateTime::fromMSecsSinceEpoch(wallMs).toString(QLatin1String(format));
}

HealthMonitor::HealthMonitor(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
{
    m_elapsed.start();
    m_bornAt = now();
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, &HealthMonitor::tick);

    if (core != nullptr)
    {
        // the autosave: amber until the next good copy, a Save, another show
        // or the autosave turned off (its own red toast says it the first
        // time)
        connect(core, &DtcCore::autosaveFailed, this, [this](const QString &error) {
            m_autosaveFailed = true;
            m_autosaveError = error;
            m_autosaveFailedAt = wallNow();
        });
        connect(core, &DtcCore::lastAutosaveChanged, this, [this]() {
            if (m_core->lastAutosave().isEmpty() == false)
                m_autosaveFailed = false;
        });
        connect(core, &DtcCore::saved, this, [this]() { m_autosaveFailed = false; });
        if (core->settings() != nullptr)
            connect(core->settings(), &AppSettings::autosaveChanged, this, [this]() {
                if (m_core->settings()->autosaveEnabled() == false)
                    m_autosaveFailed = false;
            });
        // a version a Save couldn't keep (3a): until a version of that show
        // is written, or another show
        if (core->versions() != nullptr)
        {
            connect(core->versions(), &ShowVersions::versionFailed, this,
                    [this](const QString &show, const QString &error, const QString &, bool, const QString &) {
                // (of the show open: a worker that ends after another show
                // was opened says nothing of this one)
                const QString key = DtcPaths::fileKey(show);
                if (key != DtcPaths::fileKey(m_core->fileName()) && key != DtcPaths::fileKey(m_core->versionOf()))
                    return;
                m_versionShow = show;
                m_versionError = error;
            });
            connect(core->versions(), &ShowVersions::versionWritten, this,
                    [this](const QString &show, const QString &, int) {
                if (m_versionShow.isEmpty() == false && DtcPaths::fileKey(show) == DtcPaths::fileKey(m_versionShow))
                {
                    m_versionShow.clear();
                    m_versionError.clear();
                }
            });
        }
        // (the engine: by its name) a plugin changed its lines: a hot plug
        // holds the universes while it reopens them
        if (core->doc() != nullptr)
            connect(core->doc()->inputOutputMap(), SIGNAL(pluginConfigurationChanged(QString,bool)),
                    this, SLOT(notePluginConfigurationChanged()));
        // back from sleep: the time asleep is no gap of the output (and the
        // USB interfaces come back: the same grace)
        if (core->power() != nullptr)
            connect(core->power(), &PowerGuard::resumed, this, &HealthMonitor::notePluginConfigurationChanged);
        // the check of the opening settled: what it found is of the opening
        // (its network cards are read in a worker: a little later too)
        if (SetupCheck *check = core->check())
        {
            connect(check, &SetupCheck::settled, this, [this]() { m_openUntilMs = now() + OpenLateMs; });
            connect(check->hidden(), &HiddenProblems::changed, this, [this]() {
                SetupCheck *check = m_core->check();
                const QStringList keys = check != nullptr ? check->hidden()->keys() : QStringList();
                m_hiddenKeys = QSet<QString>(keys.begin(), keys.end());
                publish(nullptr);
            });
        }
    }
    m_timer.start();
}

HealthMonitor::~HealthMonitor()
{
    m_timer.stop();
}

/*********************************************************************
 * The published state
 *********************************************************************/

QString HealthMonitor::level() const
{
    return m_level;
}

QString HealthMonitor::summary() const
{
    return m_summary;
}

int HealthMonitor::count() const
{
    return int(m_problems.size());
}

int HealthMonitor::unseen() const
{
    return m_unseen;
}

QVariantList HealthMonitor::problems() const
{
    return m_problems;
}

int HealthMonitor::serial() const
{
    return m_serial;
}

QVariantMap HealthMonitor::watching() const
{
    return m_watching;
}

QVariantMap HealthMonitor::universeProblems() const
{
    return m_universeProblems;
}

int HealthMonitor::padState() const
{
    return m_padState;
}

QVariantList HealthMonitor::history() const
{
    QVariantList list;
    const qint64 wall = wallNow();
    for (const HistoryEntry &e : m_history)
    {
        list.append(QVariantMap({ { "key", e.key },
                                  { "source", e.source },
                                  { "level", levelName(e.level) },
                                  { "text", e.text },
                                  { "publicText", e.publicText },
                                  { "startedAt", e.startedAt },
                                  { "endedAt", e.endedAt },
                                  { "start", clockText(e.startedAt) },
                                  { "durationMs", qMax(qint64(0), (e.endedAt >= 0 ? e.endedAt : wall) - e.startedAt) },
                                  { "running", e.endedAt < 0 } }));
    }
    return list;
}

QStringList HealthMonitor::historyForReport(int count) const
{
    // (English, the public texts only: never a path, an address, a name)
    QStringList lines;
    for (int i = 0; i < m_history.size() && i < count; i++)
    {
        const HistoryEntry &e = m_history.at(i);
        QString line = QStringLiteral("%1 · %2 · %3")
                       .arg(clockText(e.startedAt), levelName(e.level),
                            e.publicText.isEmpty() ? QStringLiteral("a problem") : e.publicText);
        line += e.endedAt < 0 ? QStringLiteral(" · still on")
                              : QStringLiteral(" · ") + durationText(e.endedAt - e.startedAt);
        lines.append(line);
    }
    return lines;
}

QVariantMap HealthMonitor::remoteState() const
{
    // (what the phone shows: the short texts, no live numbers, nothing
    // private, never a detail; the same as the pilot's order)
    QList<const Track *> shown;
    for (const Track &t : m_tracks)
    {
        if (t.shown != Ok && t.quiet == false)
            shown.append(&t);
    }
    std::sort(shown.begin(), shown.end(), [](const Track *a, const Track *b) {
        if (a->shown != b->shown)
            return a->shown > b->shown;
        if (a->shownAt != b->shownAt)
            return a->shownAt > b->shownAt;
        return a->c.key < b->c.key;
    });
    QVariantList items;
    for (int i = 0; i < shown.size() && i < 5; i++)
    {
        const Track *t = shown.at(i);
        items.append(QVariantMap({ { "level", levelName(t->shown) },
                                   { "text", t->c.remoteText.isEmpty() ? t->c.text : t->c.remoteText },
                                   { "since", clockText(t->sinceWall) } }));
    }
    // (all of them, as the «+N» of the computer: the list has five at most.
    // It changes only with the problems, never every second)
    return QVariantMap({ { "level", m_level }, { "serial", m_serial }, { "count", int(shown.size()) }, { "items", items } });
}

void HealthMonitor::markSeen()
{
    bool any = false;
    for (Track &t : m_tracks)
    {
        if (t.shown != Ok && t.seen == false)
        {
            t.seen = true;
            any = true;
        }
    }
    if (any)
        publish(nullptr);
}

void HealthMonitor::report(const QString &key, const QString &level, const QString &text, const QString &detail,
                           const QString &page, const QString &publicText, const QString &remoteText)
{
    if (key.isEmpty() || text.isEmpty())
        return;
    Candidate c;
    c.key = QStringLiteral("report:") + key;
    c.source = QStringLiteral("report");
    c.level = level == QLatin1String("error") ? Error : Warning;
    c.text = text;
    // (the phone: what the reporter says it may see, never its text, which
    // may name a folder or an address)
    c.remoteText = remoteText.isEmpty() ? tr("A problem on the computer") : remoteText;
    c.detail = detail;
    c.page = page;
    if (page.isEmpty() == false)
        c.target = QVariantMap({ { "page", page } });
    c.publicText = publicText.isEmpty() ? QStringLiteral("A problem reported (%1)").arg(key) : publicText;
    m_reports.insert(c.key, c);
    // (at once: a report has no delays of its own)
    tick();
}

void HealthMonitor::clearReport(const QString &key)
{
    if (m_reports.remove(QStringLiteral("report:") + key) > 0)
        tick();
}

/*********************************************************************
 * The clock, the timer
 *********************************************************************/

void HealthMonitor::start()
{
    m_timer.start();
}

void HealthMonitor::stop()
{
    m_timer.stop();
}

bool HealthMonitor::running() const
{
    return m_timer.isActive();
}

qint64 HealthMonitor::now() const
{
    return m_clock ? m_clock() : m_elapsed.elapsed();
}

qint64 HealthMonitor::wallNow() const
{
    return m_clock ? m_wallBase + m_clock() : QDateTime::currentMSecsSinceEpoch();
}

void HealthMonitor::setClockForTest(const std::function<qint64()> &now)
{
    m_clock = now;
    if (m_clock)
        m_wallBase = QDateTime::currentMSecsSinceEpoch() - m_clock();
    // (the start of the program, on that clock)
    m_bornAt = this->now();
}

void HealthMonitor::setNetworkSnapshotForTest(const NetworkWatcher::Snapshot &snapshot)
{
    m_testSnapshot = snapshot;
    m_hasTestSnapshot = snapshot.isEmpty() == false;
}

void HealthMonitor::setCpuReaderForTest(const std::function<QPair<int, int>()> &reader)
{
    m_cpuReader = reader;
}

void HealthMonitor::setDeviceStatesSource(const std::function<QVariantList()> &source)
{
    m_deviceStates = source;
}

void HealthMonitor::setBackupSource(const std::function<QVariantMap()> &source)
{
    m_backup = source;
}

void HealthMonitor::notePluginConfigurationChanged()
{
    m_reconfiguredFlag = true;
}

void HealthMonitor::showCleared()
{
    // (a new show, another one opened: the failures of the one that went)
    m_autosaveFailed = false;
    m_autosaveError.clear();
    m_versionShow.clear();
    m_versionError.clear();
    // (its opening has a window of its own, also when the last one's check
    // still waited)
    m_openSettlingSince = -1;
}

void HealthMonitor::tick()
{
    const Readings readings = gather();
    evaluate(readings, now());
}

/*********************************************************************
 * The readings
 *********************************************************************/

QList<SetupControllerState> HealthMonitor::controllerStates(const QHash<QString, int> &mappings,
                                                            QHash<QString, qint64> *since) const
{
    // Item 4 («Los controladores MIDI se reconectan solos»): the states of
    // the enabled controllers as ControlMapper::deviceStates() gives them,
    // the source «Revisar» reads too (the devices that went, those that don't
    // open, with since when; from the patches only). A test may give another
    // source (setDeviceStatesSource())
    if (m_core == nullptr || m_core->doc() == nullptr)
        return QList<SetupControllerState>();
    QList<SetupControllerState> states;
    const QVariantList source = m_deviceStates ? m_deviceStates()
                              : m_core->mapping() != nullptr ? m_core->mapping()->deviceStates()
                                                             : QVariantList();
    for (const QVariant &v : source)
    {
        const QVariantMap d = v.toMap();
        SetupControllerState state;
        state.key = d.value("key").toString();
        state.name = d.value("name").toString();
        if (state.name.isEmpty())
            state.name = state.key.section('|', 1);
        state.kind = d.value("kind").toString();
        state.universe = d.value("universe", -1).toInt();
        // (the mappings of each device as the probes count them)
        state.mappings = m_deviceStates ? d.value("mappings").toInt() : mappings.value(state.key);
        state.state = d.value("state").toString();
        state.reason = d.value("reason").toString();
        state.watched = d.value("watched").toBool();
        const qint64 at = d.value("since", -1).toLongLong();
        if (since != nullptr && at > 0)
            since->insert(state.key, at);
        states.append(state);
    }
    if (m_deviceStates)
        return states;
    InputOutputMap *io = m_core->doc()->inputOutputMap();

    // (w5fix) a controller with mappings that wasn't there when the show
    // opened, of a plugin whose ports aren't found by their name (it never
    // waits): its input took the line of its number or none. The record of
    // the input the show asked for and didn't get says it
    // (InputOutputMap::unmatchedPatches(): the records only, no plugin is
    // asked): "absent", the key «Revisar» uses
    QSet<QString> listed;
    for (const SetupControllerState &state : std::as_const(states))
        listed.insert(state.key);
    for (const InputOutputMap::UnmatchedPatch &patch : io->unmatchedPatches())
    {
        if (patch.role != InputOutputMap::UnmatchedPatch::Input || patch.name.isEmpty() ||
            patch.universe >= io->universesCount())
            continue;
        const QString key = patch.plugin + '|' + patch.name;
        if (listed.contains(key) || mappings.value(key) <= 0)
            continue;
        listed.insert(key);
        SetupControllerState state;
        state.key = key;
        state.name = patch.name;
        state.kind = patch.plugin.contains(QLatin1String("MIDI"), Qt::CaseInsensitive)  ? QStringLiteral("midi")
                     : patch.plugin.contains(QLatin1String("OSC"), Qt::CaseInsensitive) ? QStringLiteral("osc")
                                                                                         : QStringLiteral("dmx");
        state.universe = int(patch.universe);
        state.mappings = mappings.value(key);
        state.state = QStringLiteral("absent");
        states.append(state);
    }
    return states;
}

HealthMonitor::Readings HealthMonitor::gather()
{
    Readings r;
    if (m_core == nullptr || m_core->doc() == nullptr)
        return r;
    Doc *doc = m_core->doc();
    InputOutputMap *io = doc->inputOutputMap();
    NetworkWatcher *watcher = m_core->io() != nullptr ? m_core->io()->network() : nullptr;

    // the environment: from the patches (lineName(), lineGone(), isOpen())
    // and the snapshot of the network cards, never a plugin's lines. (A show
    // loading: its patches aren't all made yet, nothing is read)
    r.environmentRead = doc->isClearingOrLoading() == false;
    if (r.environmentRead)
    {
        NetworkWatcher::Snapshot snapshot;
        if (m_hasTestSnapshot)
            snapshot = m_testSnapshot;
        // (nothing watched: nothing is read, its last snapshot may be old)
        else if (watcher != nullptr && watcher->isWatching() && watcher->hasSnapshot())
            snapshot = watcher->snapshot();
        const QHash<QString, int> mappings = SetupProbes::mappingsPerDevice(m_core->mapping());
        r.environment += SetupProbes::outputs(doc, QList<SetupProbes::RequestedOutput>(), snapshot, watcher);
        r.environment += SetupProbes::network(doc, snapshot, mappings, watcher);
        const QList<SetupControllerState> states = controllerStates(mappings, &r.controllerSince);
        r.environment += SetupProbes::controllers(states);

        // what it watches («Vigilando…»)
        for (quint32 u = 0; u < io->universesCount(); u++)
        {
            for (int i = 0; i < io->outputPatchesCount(u); i++)
            {
                const OutputPatch *patch = io->outputPatch(u, i);
                if (patch != nullptr && patch->isPatched() && patch->lineGone() == false && patch->isOpen())
                {
                    r.universesOut++;
                    break;
                }
            }
        }
        for (const SetupControllerState &state : states)
        {
            // (one that wasn't there at the opening isn't watched)
            if (state.mappings > 0 && state.universe >= 0 && state.state != QLatin1String("absent") &&
                r.controllers.contains(state.name) == false)
                r.controllers.append(state.name);
        }
        if (watcher != nullptr)
            r.networks = watcher->watchedAddresses();
    }

    // the engine: its counters (relaxed atomics), never a lock
    MasterTimer *timer = doc->masterTimer();
    r.ticking = timer->isTicking();
    r.timerStartFailed = timer->startFailed();
    r.ticksDone = timer->ticksDone();
    r.lateTicks = timer->lateTicks();
    r.longestGapMs = timer->takeLongestGapMs();
    r.msSinceLastTick = timer->msSinceLastTick();
    r.timerStarts = timer->startCount();
    r.frequency = int(MasterTimer::frequency());
    r.skippedFrames = io->skippedFrames();
    // (the list of the universes changes in this thread only)
    const QList<Universe *> universes = io->universes();
    for (int i = 0; i < universes.size(); i++)
    {
        const Universe *universe = universes.at(i);
        if (universe == nullptr)
            continue;
        UniverseReading u;
        u.index = i;
        u.running = universe->isRunning();
        u.framesDone = universe->framesDone();
        u.droppedFrames = universe->droppedFrames();
        r.universes.append(u);
    }
    r.reconfigured = m_reconfiguredFlag;
    m_reconfiguredFlag = false;

    // the processor
    if (m_cpuReader)
    {
        const QPair<int, int> loads = m_cpuReader();
        r.processCpu = loads.first;
        r.systemCpu = loads.second;
    }
    else
    {
        r.processCpu = m_core->cpuLoad();
        r.systemCpu = m_core->systemCpuLoad();
    }

    // the power, the remote
    if (PowerGuard *power = m_core->power())
    {
        r.onBattery = power->onBattery();
        r.batteryLow = power->batteryLow();
        r.batteryPercent = power->batteryPercent();
    }
    r.showMode = m_core->settings() != nullptr && m_core->settings()->showMode();
    if (RemoteServer *remote = m_core->remote())
    {
        r.remoteEnabled = remote->enabled();
        r.remoteRunning = remote->running();
        r.remoteOnNetwork = remote->onNetwork();
        r.remoteClients = remote->clients();
        r.remoteError = remote->lastError();
    }
    r.lastAutosave = m_core->lastAutosave();

    // what other parts own: pulled, never pushed
    r.newerSafety = m_core->newerShowSafety() && m_core->newerShowSafetyAcknowledged();
    if (m_core->dmxInputs() != nullptr)
        r.inputsLost = m_core->dmxInputs()->lost();
    r.liveSnapshotFailed = m_core->liveSnapshot() != nullptr && m_core->liveSnapshot()->writeFailed();
    r.guiStalls = GuiWatchdog::stalls();
    r.guiLastStallMs = GuiWatchdog::lastStallMs();
    // (Parte 2 · 3b: Core.backup.state, once the second copy exists)
    if (m_backup)
        r.backup = m_backup();

    // the opening of the show, «Ocultar por ahora»
    if (SetupCheck *check = m_core->check())
    {
        r.openSettling = check->settling();
        const QStringList keys = check->hidden()->keys();
        r.hidden = QSet<QString>(keys.begin(), keys.end());
    }
    return r;
}

/*********************************************************************
 * The judgement
 *********************************************************************/

void HealthMonitor::evaluate(const Readings &readings, qint64 nowMs)
{
    // (it didn't look for a while: the window was stuck, the computer slept.
    // What stood still meanwhile is measured from now: a stall needs two
    // looks in a row)
    m_lookedAgain = m_lastEvalAt >= 0 && nowMs - m_lastEvalAt > KLookGapMs;
    m_lastEvalAt = nowMs;
    QList<Candidate> candidates;
    environmentCandidates(readings, candidates);
    QSet<int> stalled;
    engineCandidates(readings, nowMs, &stalled, candidates);
    timingCandidates(readings, nowMs, stalled, candidates);
    cpuCandidates(readings, nowMs, candidates);
    otherCandidates(readings, nowMs, candidates);
    m_hiddenKeys = readings.hidden;
    apply(candidates, readings, nowMs);
    guiStalls(readings, nowMs);
    updateWatching(readings);
    publish(&readings);
}

void HealthMonitor::environmentCandidates(const Readings &r, QList<Candidate> &out) const
{
    if (r.environmentRead == false)
        return;
    for (const SetupProblem &p : r.environment)
    {
        Candidate c;
        c.key = p.key;
        c.environment = true;
        c.level = p.severity == SetupProblem::Grave ? Error : Warning;
        c.detail = p.detail;
        c.publicText = p.publicText;
        // (the target keeps the universes of a controller too: «Revisar»
        // sorts by them; only an output's and a network's mark their rows of
        // Salidas, c.universes: a controller's input universe may send a
        // working output)
        c.target = p.target.toMap();
        c.page = p.target.page;
        const QString name = p.target.device.section('|', 1);
        const QString model = controllerModel(name);
        if (p.kind == QLatin1String(SetupProbes::OutputWaiting))
        {
            c.source = QStringLiteral("outputs");
            c.text = (p.stillSent ? tr("%1: an output without interface") : tr("%1 without interface"))
                     .arg(universesText(p.target.universes));
            c.universes = p.target.universes;
            c.enterMs = KOutputEnterMs;
        }
        else if (p.kind == QLatin1String(SetupProbes::OutputOpenFailed))
        {
            c.source = QStringLiteral("outputs");
            c.text = tr("%1: the interface doesn't open").arg(universesText(p.target.universes));
            c.universes = p.target.universes;
            c.enterMs = KOutputEnterMs;
        }
        else if (p.kind == QLatin1String(SetupProbes::NetworkDown))
        {
            // (the address only on this screen: never to the phone)
            c.source = QStringLiteral("network");
            c.text = p.title;
            c.remoteText = tr("Network disconnected");
            c.universes = p.target.universes;
            c.enterMs = KNetworkEnterMs;
        }
        else if (p.kind == QLatin1String(SetupProbes::ControllerMissing))
        {
            // (item 4 tells a controller that goes and comes back)
            c.source = QStringLiteral("controllers");
            c.text = tr("%1 disconnected").arg(name);
            c.remoteText = model.isEmpty() ? tr("Controller disconnected") : tr("%1 disconnected").arg(model);
            c.enterMs = KControllerEnterMs;
            c.selfTold = true;
            c.sinceMs = r.controllerSince.value(p.target.device, -1);
        }
        else if (p.kind == QLatin1String(SetupProbes::ControllerOpenFailed))
        {
            c.source = QStringLiteral("controllers");
            c.text = p.title;
            c.remoteText = model.isEmpty() ? tr("Controller doesn't open") : SetupProbes::tr("%1 doesn't open").arg(model);
            c.enterMs = KControllerEnterMs;
            c.selfTold = true;
            c.sinceMs = r.controllerSince.value(p.target.device, -1);
        }
        else if (p.kind == QLatin1String(SetupProbes::ControllerReopening))
        {
            c.source = QStringLiteral("controllers");
            c.text = p.title;
            c.remoteText = model.isEmpty() ? tr("Reconnecting a controller…") : SetupProbes::tr("Reconnecting %1…").arg(model);
            c.selfTold = true;
            c.sinceMs = r.controllerSince.value(p.target.device, -1);
        }
        else
        {
            // (the setup that never worked here is «Revisar»'s: no output at
            // all, an output of another computer, a device not enabled)
            continue;
        }
        if (c.remoteText.isEmpty())
            c.remoteText = c.text;
        out.append(c);
    }
}

void HealthMonitor::engineCandidates(const Readings &r, qint64 now, QSet<int> *stalled, QList<Candidate> &out)
{
    const int frequency = r.frequency > 0 ? r.frequency : 50;
    // the ticks: started and still (isTicking() is only the start flag)
    if (m_hasCounters == false || r.ticksDone != m_prevTicks || r.ticking == false || m_lookedAgain)
        m_ticksChangedAt = now;
    const qint64 timerStill = r.ticking ? now - m_ticksChangedAt : 0;
    // (w5fix: the timer standing still now, or at the last look and ticking
    // again: its gap and its periods are this stall's, timingCandidates
    // leaves them to the engine)
    const bool timerStalled = timerStill >= KStallMs;
    m_timerStallEnded = m_timerStalled && timerStalled == false;
    m_timerStalled = timerStalled;

    // the universes: a started one whose frames stand while the ticks move
    QHash<int, UniverseTrack> tracks;
    int firstStalled = -1;
    qint64 universeStill = 0;
    qint64 universeSince = -1;
    for (const UniverseReading &u : r.universes)
    {
        UniverseTrack t = m_universeTracks.value(u.index);
        const bool known = m_universeTracks.contains(u.index);
        // (another universe at that place: a show opened, its counters anew)
        if (known && u.framesDone < t.framesDone)
            t = UniverseTrack();
        if (known == false || t.changedAt < 0 || u.framesDone != t.framesDone || u.running == false || r.ticking == false ||
            m_lookedAgain)
        {
            t.changedAt = now;
            t.ticksAtChange = r.ticksDone;
        }
        t.framesDone = u.framesDone;
        const bool wasStalled = t.stalled;
        t.stalled = u.running && r.ticking && now - t.changedAt >= KStallMs && r.ticksDone > t.ticksAtChange &&
                    r.ticksDone - t.ticksAtChange >= quint64(frequency);
        t.stallEnded = wasStalled && t.stalled == false;
        if (t.stalled)
        {
            stalled->insert(u.index);
            if (firstStalled < 0)
            {
                firstStalled = u.index;
                universeStill = now - t.changedAt;
                universeSince = t.changedAt;
            }
        }
        tracks.insert(u.index, t);
    }
    m_universeTracks = tracks;
    m_engineStallSince = -1;

    Candidate c;
    c.key = QStringLiteral("engine");
    c.source = QStringLiteral("engine");
    c.level = Error;
    c.text = tr("The output stands still");
    c.remoteText = c.text;
    // (its toast takes the place of the late frames' of the same stall)
    c.toastKey = QStringLiteral("frames");
    // (w5fix) a start that didn't make the timer tick: the timer's own flag
    // (a stop by hand, the offline frames of the tests, never set it)
    if (r.timerStartFailed && r.ticking == false && r.environmentRead)
    {
        c.detail = tr("The timer of the output didn't start.") + ' ' + tr("Save the show and start the program again.");
        c.publicText = QStringLiteral("The output timer did not start");
        out.append(c);
        return;
    }
    if (timerStill < KStallMs && firstStalled < 0)
        return;
    if (timerStill >= KStallMs)
    {
        c.detail = tr("The timer of the output has not ticked for %1 s.").arg(timerStill / 1000);
        c.publicText = QStringLiteral("The output timer stalled");
        m_engineStallSince = m_ticksChangedAt;
    }
    else
    {
        c.detail = tr("Universe %1 has produced no frames for %2 s.").arg(firstStalled + 1).arg(universeStill / 1000);
        c.publicText = QStringLiteral("A universe stopped producing frames");
        m_engineStallSince = universeSince;
    }
    c.detail += ' ' + tr("Save the show and start the program again.");
    out.append(c);
}

void HealthMonitor::timingCandidates(const Readings &r, qint64 now, const QSet<int> &stalled, QList<Candidate> &out)
{
    const int frequency = r.frequency > 0 ? r.frequency : 50;
    // not judged: the program just started, the timer just started (each show
    // load stops and starts it), a plugin just changed its lines (a hot plug
    // holds the universes while it reopens them: the interface itself is the
    // problem), the timer not ticking (the engine says it)
    if (m_hasCounters == false || r.timerStarts != m_lastStarts)
    {
        m_timerStartedAt = now;
        m_lastStarts = r.timerStarts;
    }
    if (r.reconfigured)
        m_reconfiguredAt = now;
    const bool graced = now - m_bornAt < KStartGraceMs || r.ticking == false ||
                        (m_timerStartedAt >= 0 && now - m_timerStartedAt < KTimerGraceMs) ||
                        (m_reconfiguredAt >= 0 && now - m_reconfiguredAt < KReconfigureGraceMs);

    // the frames lost since the last reading: periods the timer missed,
    // frames no universe got, what each universe dropped (the most of them
    // counts; one the engine says stands still, or that just came back from
    // it, dropped them for its stall: the engine's)
    Sample sample;
    sample.at = now;
    sample.wall = wallNow();
    for (const UniverseReading &u : r.universes)
    {
        UniverseTrack &t = m_universeTracks[u.index];
        if (t.droppedKnown && u.droppedFrames > t.dropped && stalled.contains(u.index) == false && t.stallEnded == false)
            sample.drops.insert(u.index, int(qMin(u.droppedFrames - t.dropped, quint64(1000000))));
        t.dropped = u.droppedFrames;
        t.droppedKnown = true;
    }
    // (half a minute or more between two ticks: the computer slept, its
    // periods are no late frames; a real stall that long is the engine's,
    // «La salida no avanza». w5fix: a look after the pilot missed some (its
    // window's timer stands still when the computer sleeps too) that finds
    // the last tick that long ago: back from sleep, before the timer's first
    // tick)
    const bool slept = r.longestGapMs >= KSleepGapMs ||
                       (m_lookedAgain && r.ticking && r.msSinceLastTick >= KSleepGapMs);
    quint64 late = 0;
    if (m_hasCounters)
    {
        // (the periods a stall the engine said missed are the stall's)
        if (slept == false && m_timerStallEnded == false)
            late += r.lateTicks >= m_prevLate ? r.lateTicks - m_prevLate : 0;
        late += r.skippedFrames >= m_prevSkipped ? r.skippedFrames - m_prevSkipped : 0;
    }
    m_prevTicks = r.ticksDone;
    m_prevLate = r.lateTicks;
    m_prevSkipped = r.skippedFrames;
    m_hasCounters = true;
    // (the gap of a stall in progress counts too; not the sleep, nor the
    // gap of a stall the engine said, which just ended)
    qint64 gap = qMax(r.longestGapMs, r.ticking && r.msSinceLastTick > 0 ? r.msSinceLastTick : qint64(0));
    if (slept || m_timerStallEnded)
        gap = r.ticking && r.msSinceLastTick > 0 && r.msSinceLastTick < KSleepGapMs ? r.msSinceLastTick : 0;
    if (graced)
    {
        late = 0;
        gap = 0;
        sample.drops.clear();
    }
    sample.late = int(qMin(late, quint64(1000000)));
    sample.gapMs = gap;
    m_samples.append(sample);
    while (m_samples.isEmpty() == false && now - m_samples.first().at >= 60000)
        m_samples.removeFirst();

    // (w5fix) a stall the engine says now: what the output lost since it
    // began is the engine's, one problem and not two (also what this source
    // counted in its first second; a freeze shorter than the engine's 2 s is
    // judged here)
    for (Sample &s : m_samples)
    {
        if (m_timerStalled && s.at > m_ticksChangedAt)
        {
            s.late = 0;
            s.gapMs = 0;
        }
        for (auto it = m_universeTracks.cbegin(); it != m_universeTracks.cend(); ++it)
        {
            if (it->stalled && s.at > it->changedAt)
                s.drops.remove(it.key());
        }
    }

    int lost5 = 0, lost15 = 0;
    qint64 gap5 = 0, gap15 = 0;
    qint64 bigGapWall = -1;
    for (const Sample &s : std::as_const(m_samples))
    {
        const int lost = sampleLost(s);
        if (now - s.at < 15000)
        {
            lost15 += lost;
            if (s.gapMs >= gap15 && s.gapMs > 0)
            {
                gap15 = s.gapMs;
                bigGapWall = s.wall;
            }
        }
        if (now - s.at < 5000)
        {
            lost5 += lost;
            gap5 = qMax(gap5, s.gapMs);
        }
    }
    // the thresholds, of the frames of 5 s: 2 % a warning, 10 % an error
    const int window = 5 * frequency;
    const int warning = int(std::ceil(window * 0.02 - 1e-9));
    const int error = int(std::ceil(window * 0.10 - 1e-9));
    const bool enterError = lost5 >= error || gap5 >= KErrorGapMs;
    const bool enterWarning = lost5 >= warning;
    const bool quiet = lost15 <= 2 && gap15 < KQuietGapMs;
    switch (m_timingLevel)
    {
    case Ok:
        m_timingLevel = enterError ? Error : enterWarning ? Warning : Ok;
        break;
    case Warning:
        if (enterError)
            m_timingLevel = Error;
        else if (quiet)
            m_timingLevel = Ok;
        break;
    case Error:
        // (down to a warning when the last 15 s are under the error's
        // thresholds; to nothing when they are quiet)
        if (quiet)
            m_timingLevel = Ok;
        else if (lost15 < error && gap15 < KErrorGapMs)
            m_timingLevel = Warning;
        break;
    }
    if (m_timingLevel == Ok)
        return;

    Candidate c;
    c.key = QStringLiteral("timing");
    c.source = QStringLiteral("timing");
    c.level = m_timingLevel;
    c.text = tr("Late frames");
    c.remoteText = c.text;
    c.toastKey = QStringLiteral("frames");
    c.detail = tr("%1 of %2 in the last 5 s").arg(lost5).arg(window);
    if (gap15 >= KErrorGapMs && bigGapWall >= 0)
        c.detail += QStringLiteral(" · ") + tr("the output stood still %1 s at %2")
                                              .arg(QLocale().toString(gap15 / 1000.0, 'f', 1),
                                                   clockText(bigGapWall, "HH:mm:ss"));
    c.detail += QStringLiteral(". ") + tr("Close other programs or stop some effects.");
    if (r.processCpu >= 0)
        c.detail += ' ' + tr("DMX Total Control %1 % · the whole computer %2 %.")
                          .arg(r.processCpu).arg(r.systemCpu >= 0 ? QString::number(r.systemCpu) : QStringLiteral("?"));
    c.publicText = gap5 >= KErrorGapMs
                   ? QStringLiteral("The output stood still %1 s").arg(QString::number(gap5 / 1000.0, 'f', 1))
                   : QStringLiteral("Late frames (%1 %)").arg(qRound(100.0 * lost5 / qMax(1, window)));
    out.append(c);
}

void HealthMonitor::cpuCandidates(const Readings &r, qint64 now, QList<Candidate> &out)
{
    // high for 6 s: this program from 70 % (the orange of the rail), the
    // computer from 95 %; low for 10 s: under 60 % and 85 %. Never an
    // error: the late frames are
    m_lastProcessCpu = r.processCpu;
    m_lastSystemCpu = r.systemCpu;
    const bool high = r.processCpu >= 70 || r.systemCpu >= 95;
    const bool low = r.processCpu < 60 && r.systemCpu < 85;
    if (m_cpuHigh == false)
    {
        if (high)
        {
            if (m_cpuHighSince < 0)
                m_cpuHighSince = now;
            if (now - m_cpuHighSince >= KCpuEnterMs)
            {
                m_cpuHigh = true;
                m_cpuLowSince = -1;
            }
        }
        else
        {
            m_cpuHighSince = -1;
        }
    }
    else
    {
        if (low)
        {
            if (m_cpuLowSince < 0)
                m_cpuLowSince = now;
            if (now - m_cpuLowSince >= KCpuLeaveMs)
            {
                m_cpuHigh = false;
                m_cpuHighSince = -1;
            }
        }
        else
        {
            m_cpuLowSince = -1;
        }
    }
    if (m_cpuHigh == false)
        return;

    Candidate c;
    c.key = QStringLiteral("cpu");
    c.source = QStringLiteral("cpu");
    c.level = Warning;
    c.text = tr("CPU at %1 %").arg(qMax(0, qMax(r.processCpu, r.systemCpu)));
    // (the phone: no live number, its state isn't sent again every 2 s)
    c.remoteText = tr("CPU at its limit");
    c.detail = tr("DMX Total Control %1 % · the whole computer %2 %.")
               .arg(r.processCpu >= 0 ? QString::number(r.processCpu) : QStringLiteral("?"),
                    r.systemCpu >= 0 ? QString::number(r.systemCpu) : QStringLiteral("?"))
               + ' ' + tr("Close other programs or stop some effects.");
    c.publicText = QStringLiteral("CPU busy");
    out.append(c);
}

void HealthMonitor::otherCandidates(const Readings &r, qint64 now, QList<Candidate> &out)
{
    Q_UNUSED(now)
    // the battery: amber, red in show mode or at 20 % (Part 1's bar and the
    // toast of the window tell it)
    if (r.onBattery)
    {
        Candidate c;
        c.key = QStringLiteral("battery");
        c.source = QStringLiteral("battery");
        c.level = r.batteryLow || r.showMode ? Error : Warning;
        c.text = r.batteryLow && r.batteryPercent >= 0 ? tr("Battery at %1 %").arg(r.batteryPercent) : tr("On battery");
        c.remoteText = r.batteryLow ? tr("Battery low") : tr("On battery");
        c.detail = tr("Plug in the charger.");
        c.publicText = r.batteryLow ? QStringLiteral("Battery low") : QStringLiteral("On battery");
        c.selfTold = true;
        out.append(c);
    }

    // the remote control: without a network, only when it had one (or a
    // phone) this session; stopped by an error (its port in use)
    if ((r.remoteRunning && r.remoteOnNetwork) || r.remoteClients > 0)
        m_remoteHadNetwork = true;
    if (r.remoteEnabled)
    {
        Candidate c;
        c.key = QStringLiteral("remote");
        c.source = QStringLiteral("remote");
        c.level = Warning;
        c.enterMs = KRemoteEnterMs;
        c.page = QStringLiteral("options");
        // (Options with its section in sight: OptionsPage.reveal())
        c.target = QVariantMap({ { "page", c.page }, { "view", "remote" } });
        if (r.remoteRunning && r.remoteOnNetwork == false && m_remoteHadNetwork)
        {
            c.text = tr("Phone without network");
            c.detail = tr("The remote control has no network: the phones can't reach it.");
            c.publicText = QStringLiteral("Remote control without a network");
        }
        else if (r.remoteRunning == false && r.remoteError.isEmpty() == false)
        {
            c.text = tr("Remote control stopped");
            c.detail = r.remoteError;
            c.publicText = QStringLiteral("Remote control stopped");
        }
        if (c.text.isEmpty() == false)
        {
            c.remoteText = c.text;
            out.append(c);
        }
    }

    // the autosave (its own red toast told it): the path only in the detail
    if (m_autosaveFailed)
    {
        Candidate c;
        c.key = QStringLiteral("autosave");
        c.source = QStringLiteral("autosave");
        c.level = Warning;
        c.text = tr("Autosave failed");
        c.remoteText = c.text;
        c.detail = (m_autosaveError.isEmpty() ? QString()
                                              : tr("At %1: %2").arg(clockText(m_autosaveFailedAt), m_autosaveError) + ' ')
                   + tr("The changes not saved are not protected: save the show (Ctrl+S).");
        c.publicText = QStringLiteral("Autosave failed");
        c.page = QStringLiteral("options");
        c.target = QVariantMap({ { "page", c.page }, { "view", "autosave" } });
        c.selfTold = true;
        out.append(c);
    }

    // a show with newer safety settings, after «Entendido» (3a: its bar told
    // it): red, seen, until another show
    if (r.newerSafety)
    {
        Candidate c;
        c.key = QStringLiteral("newerSafety");
        c.source = QStringLiteral("safety");
        c.level = Error;
        c.text = tr("Safety settings not applied");
        c.remoteText = c.text;
        c.detail = tr("This show was saved by a newer version with safety settings this one doesn't apply. "
                      "Open it with that version.");
        c.publicText = QStringLiteral("Show with newer safety settings");
        c.seen = true;
        c.selfTold = true;
        out.append(c);
    }

    // a version a Save couldn't keep (3a: its notice told it)
    if (m_versionShow.isEmpty() == false)
    {
        Candidate c;
        c.key = QStringLiteral("versions");
        c.source = QStringLiteral("versions");
        c.level = Warning;
        c.text = tr("Previous version not kept");
        c.remoteText = c.text;
        c.detail = tr("The show was saved, but its previous version couldn't be kept: %1").arg(m_versionError);
        c.publicText = QStringLiteral("Previous version of the show not kept");
        c.selfTold = true;
        out.append(c);
    }

    // the DMX mixed in that stopped coming
    if (r.inputsLost.isEmpty() == false)
    {
        Candidate c;
        c.key = QStringLiteral("dmxInput");
        c.source = QStringLiteral("inputs");
        c.level = Warning;
        c.text = tr("%1: the DMX input doesn't come").arg(universesText(r.inputsLost));
        c.remoteText = c.text;
        c.detail = tr("The lights stay with the last it sent. Outputs says what each input is waiting for; "
                      "«DMX input» there takes it out.");
        c.publicText = QStringLiteral("DMX input lost");
        c.enterMs = KOutputEnterMs;
        c.page = QStringLiteral("outputs");
        c.target = QVariantMap({ { "page", c.page } });
        out.append(c);
    }

    // the live snapshot not written (item 2)
    if (r.liveSnapshotFailed)
    {
        Candidate c;
        c.key = QStringLiteral("liveSnapshot");
        c.source = QStringLiteral("snapshot");
        c.level = Warning;
        c.text = tr("No live snapshot");
        c.remoteText = c.text;
        c.detail = tr("What plays can't be kept on the disk: after an unexpected close it couldn't come back. "
                      "Check the free space of the disk.");
        c.publicText = QStringLiteral("Live snapshot not written");
        out.append(c);
    }

    // Parte 2 · 3b: the second copy (its own toasts tell its failures). Its
    // text may name its folder: this screen only; the phone and the bug
    // report get what the seam says they may (never its text)
    const QString backup = r.backup.value("state").toString();
    if (backup.isEmpty() == false && backup != QLatin1String("ok") && backup != QLatin1String("off") &&
        backup != QLatin1String("copying") && r.backup.value("text").toString().isEmpty() == false)
    {
        Candidate c;
        c.key = QStringLiteral("backup");
        c.source = QStringLiteral("backup");
        c.level = Warning;
        c.text = r.backup.value("text").toString();
        c.remoteText = r.backup.value("remoteText").toString();
        if (c.remoteText.isEmpty())
            c.remoteText = tr("Second copy pending");
        c.detail = r.backup.value("detail").toString();
        c.publicText = r.backup.value("publicText").toString();
        if (c.publicText.isEmpty())
            c.publicText = QStringLiteral("Second copy pending");
        c.page = QStringLiteral("options");
        c.target = QVariantMap({ { "page", c.page }, { "view", "backup" } });
        c.selfTold = true;
        out.append(c);
    }
    // (Parte 2 · 3b, w6fix) a copy another computer had changed, kept aside
    // in the second folder: its toast said it; here until another show is
    // opened (a problem of its own: a copy waiting at the same time is
    // listed too)
    const QVariantMap aside = r.backup.value("aside").toMap();
    if (aside.value("text").toString().isEmpty() == false)
    {
        Candidate c;
        c.key = QStringLiteral("backup.aside");
        c.source = QStringLiteral("backup");
        c.level = Warning;
        c.text = aside.value("text").toString();
        c.remoteText = aside.value("remoteText").toString();
        if (c.remoteText.isEmpty())
            c.remoteText = c.text;
        c.detail = aside.value("detail").toString();
        c.publicText = aside.value("publicText").toString();
        if (c.publicText.isEmpty())
            c.publicText = QStringLiteral("Second copy: a file changed elsewhere was kept aside");
        c.page = QStringLiteral("options");
        c.target = QVariantMap({ { "page", c.page }, { "view", "backup" } });
        c.selfTold = true;
        out.append(c);
    }

    // what later parts report
    for (const Candidate &c : std::as_const(m_reports))
        out.append(c);
}

void HealthMonitor::guiStalls(const Readings &r, qint64 now)
{
    // (item 2's watchdog: one measure. A stall is over when it can be
    // shown: the history only, never a problem now)
    if (r.guiStalls < m_guiStallsSeen)
        m_guiStallsSeen = r.guiStalls;
    if (r.guiStalls <= m_guiStallsSeen)
        return;
    if (m_guiStallPendingSince < 0)
        m_guiStallPendingSince = now;
    qint64 ms = -1;
    if (r.guiLastStallMs > 0 && r.guiLastStallMs != m_guiLastStallSeen)
        ms = r.guiLastStallMs;
    // (it was told, its end not yet: at least the watchdog's 5 s)
    else if (now - m_guiStallPendingSince >= 5000)
        ms = GuiWatchdog::kStallMs;
    if (ms < 0)
        return;
    m_guiStallsSeen = r.guiStalls;
    m_guiLastStallSeen = r.guiLastStallMs;
    m_guiStallPendingSince = -1;
    const qint64 wall = wallNow();
    HistoryEntry e;
    e.id = m_nextHistoryId++;
    e.key = QStringLiteral("gui");
    e.source = QStringLiteral("gui");
    e.level = Warning;
    e.text = tr("The screen froze %1 s").arg(QLocale().toString(ms / 1000.0, 'f', 1));
    e.publicText = QStringLiteral("The window froze %1 s").arg(QString::number(ms / 1000.0, 'f', 1));
    e.startedAt = wall - ms;
    e.endedAt = wall;
    m_history.prepend(e);
    while (m_history.size() > HistorySize)
        m_history.removeLast();
    emit historyChanged();
}

/** The key of the toast of $c */
static QString toastKeyOf(const HealthMonitor::Candidate &c)
{
    return c.toastKey.isEmpty() ? c.key : c.toastKey;
}

void HealthMonitor::apply(const QList<Candidate> &candidates, const Readings &r, qint64 now)
{
    // (the opening of a show: what is missing now is of the opening, amber.
    // While its check waits, OpenBoundMs at most: the dialogs of the start
    // can hold it for long, what is lost meanwhile is lost)
    if (r.openSettling == false)
        m_openSettlingSince = -1;
    else if (m_openSettlingSince < 0)
        m_openSettlingSince = now;
    const bool openWindow = (r.openSettling && now - m_openSettlingSince <= OpenBoundMs) ||
                            (m_openUntilMs >= 0 && now < m_openUntilMs);
    const qint64 wall = wallNow();
    QSet<QString> present;

    // the ones that ended more than 10 s ago and didn't come back: «Resuelto»
    // now (a flap is the same problem, its end was told by nobody yet).
    // First: an old end is never told after a new start of the same key
    QList<Candidate> ends;
    for (auto it = m_recent.begin(); it != m_recent.end();)
    {
        if (now - it->endedAt > FlapMs)
        {
            if (it->tellEnd)
                ends.append(it->track.c);
            it = m_recent.erase(it);
        }
        else
        {
            ++it;
        }
    }
    for (const Candidate &c : std::as_const(ends))
        emit problemResolved(c.text, toastKeyOf(c));

    for (const Candidate &c : candidates)
    {
        present.insert(c.key);
        auto it = m_tracks.find(c.key);
        if (it == m_tracks.end())
        {
            Track t;
            t.conditionSince = now;
            // (item 4 says since when)
            if (c.sinceMs > 0 && c.sinceMs <= wall)
                t.conditionSince = now - (wall - c.sinceMs);
            // (on the clock of this judgement)
            t.sinceWall = wall - (now - t.conditionSince);
            it = m_tracks.insert(c.key, t);
        }
        Track &t = *it;
        t.c = c;
        t.goneSince = -1;
        // (w5fix: a red loss of the session stays red when a show is opened
        // again while it is still missing: never «of the opening», never
        // quieted by «Ocultar por ahora»)
        if (c.environment && openWindow && t.shown != Error)
            t.sinceOpen = true;
        Level level = c.level;
        if (t.sinceOpen && level > Warning)
            level = Warning;

        if (t.shown == Ok)
        {
            if (now - t.conditionSince < c.enterMs)
                continue;
            const auto flap = m_recent.constFind(c.key);
            if (flap != m_recent.constEnd() && now - flap->endedAt <= FlapMs)
            {
                // back within 10 s: the same history line, no toast again
                // (its «Resuelto» waited for this: none either)
                const Track &old = flap->track;
                t.historyId = old.historyId;
                t.seen = old.seen;
                t.raisedTold = old.raisedTold;
                t.raisedAt = old.raisedAt;
                t.resolvedTold = old.resolvedTold;
                // (missing at the opening only if it went while the show
                // opened: back and lost again later is lost in the session)
                t.sinceOpen = t.sinceOpen || (old.sinceOpen && flap->inOpenWindow);
                if (t.sinceOpen && level > Warning)
                    level = Warning;
                t.sinceWall = old.sinceWall;
                t.shownAt = old.shownAt;
                t.shown = old.shown;
                m_recent.remove(c.key);
                if (HistoryEntry *e = historyEntry(t.historyId))
                {
                    e->endedAt = -1;
                    emit historyChanged();
                }
                qCInfo(lcDtc).noquote() << QStringLiteral("health: back, %1").arg(c.publicText);
                if (level < t.shown)
                    t.shown = level;
            }
            else
            {
                t.shown = level;
                t.shownAt = now;
                t.seen = c.seen;
                // (w5fix: an amber one hidden for now is quiet: it doesn't
                // flash the pilot nor the phone)
                if (c.seen == false && (level == Warning && m_hiddenKeys.contains(c.key)) == false)
                    m_serial++;
                t.historyId = addHistory(t);
                qCInfo(lcDtc).noquote() << QStringLiteral("health: %1 %2")
                                           .arg(level == Error ? QStringLiteral("ERROR") : QStringLiteral("WARNING"),
                                                c.publicText);
                if (level == Error && c.selfTold == false && t.sinceOpen == false)
                {
                    t.raisedTold = true;
                    t.raisedAt = now;
                    emit problemRaised(c.text, firstSentence(c.detail), toastKeyOf(c));
                }
                continue;
            }
        }

        if (level > t.shown)
        {
            // up at once: not seen any more
            t.shown = level;
            t.seen = false;
            t.lowerSince = -1;
            m_serial++;
            if (HistoryEntry *e = historyEntry(t.historyId))
            {
                e->level = qMax(e->level, level);
                e->text = c.text;
                e->publicText = c.publicText;
                emit historyChanged();
            }
            qCInfo(lcDtc).noquote() << QStringLiteral("health: now %1, %2")
                                       .arg(level == Error ? QStringLiteral("ERROR") : QStringLiteral("WARNING"),
                                            c.publicText);
            if (level == Error && c.selfTold == false && t.sinceOpen == false && t.raisedTold == false)
            {
                t.raisedTold = true;
                t.raisedAt = now;
                emit problemRaised(c.text, firstSentence(c.detail), toastKeyOf(c));
            }
        }
        else if (level < t.shown)
        {
            // down after the leave delay of the higher level
            if (t.lowerSince < 0)
                t.lowerSince = now;
            if (now - t.lowerSince >= c.leaveMs)
            {
                t.shown = level;
                t.lowerSince = -1;
            }
        }
        else
        {
            t.lowerSince = -1;
        }
    }

    // (w5fix) a stall of the output is one problem: the engine's takes over
    // the late frames raised in this stall's first second (their toast moved
    // to the engine's, the same toast key: it took its place on the screen;
    // their end is no «Resuelto», they moved)
    if (m_engineStallSince >= 0 && present.contains(QStringLiteral("engine")))
    {
        const auto timing = m_tracks.find(QStringLiteral("timing"));
        if (timing != m_tracks.end() && timing->raisedTold && timing->raisedAt > m_engineStallSince)
            timing->raisedTold = false;
    }

    // the ones whose condition went: cleared after their leave delay
    for (auto it = m_tracks.begin(); it != m_tracks.end();)
    {
        Track &t = *it;
        // (the environment not read now, a show loading: as it was)
        if (present.contains(it.key()) || (t.c.environment && r.environmentRead == false))
        {
            ++it;
            continue;
        }
        if (t.shown == Ok)
        {
            it = m_tracks.erase(it);
            continue;
        }
        if (t.goneSince < 0)
            t.goneSince = now;
        if (now - t.goneSince < t.c.leaveMs)
        {
            ++it;
            continue;
        }
        endHistory(t.historyId, wall);
        if (const HistoryEntry *e = historyEntry(t.historyId))
            qCInfo(lcDtc).noquote() << QStringLiteral("health: OK %1 (%2)")
                                       .arg(t.c.publicText, durationText(e->endedAt - e->startedAt));
        // (gone with a show that went: nothing to tell. w5fix: «Resuelto»
        // once it doesn't come back within FlapMs, at the top of a later
        // judgement: told for a flap, it came back with nothing said)
        const bool showChanged = t.c.environment && openWindow;
        Ended ended;
        ended.track = t;
        ended.endedAt = now;
        ended.tellEnd = t.raisedTold && t.resolvedTold == false && showChanged == false && t.c.selfTold == false;
        ended.inOpenWindow = openWindow;
        m_recent.insert(it.key(), ended);
        it = m_tracks.erase(it);
    }
}

void HealthMonitor::publish(const Readings *r)
{
    Q_UNUSED(r)
    QList<Track *> shown;
    for (Track &t : m_tracks)
    {
        // «Ocultar por ahora» quiets an amber one, never a red loss
        t.quiet = t.shown == Warning && m_hiddenKeys.contains(t.c.key);
        if (t.shown != Ok && t.quiet == false)
            shown.append(&t);
    }
    std::sort(shown.begin(), shown.end(), [](const Track *a, const Track *b) {
        if (a->shown != b->shown)
            return a->shown > b->shown;
        if (a->shownAt != b->shownAt)
            return a->shownAt > b->shownAt;
        return a->c.key < b->c.key;
    });

    QVariantList problems;
    QVariantMap universes;
    Level worst = Ok;
    int unseen = 0;
    bool errorUnseen = false;
    for (const Track *t : std::as_const(shown))
    {
        worst = qMax(worst, t->shown);
        unseen += t->seen ? 0 : 1;
        errorUnseen = errorUnseen || (t->shown == Error && t->seen == false);
        QVariantMap target = t->c.target;
        if (target.isEmpty() && t->c.page.isEmpty() == false)
            target.insert("page", t->c.page);
        problems.append(QVariantMap({ { "key", t->c.key },
                                      { "source", t->c.source },
                                      { "level", levelName(t->shown) },
                                      { "text", t->c.text },
                                      { "detail", t->c.detail },
                                      { "publicText", t->c.publicText },
                                      { "page", t->c.page },
                                      { "target", target },
                                      { "since", clockText(t->sinceWall) },
                                      { "sinceMs", t->sinceWall },
                                      { "seen", t->seen },
                                      { "sinceOpen", t->sinceOpen } }));
        for (int u : t->c.universes)
        {
            const QString key = QString::number(u);
            if (universes.contains(key) && universes.value(key).toMap().value("level").toString() == QLatin1String("error"))
                continue;
            universes.insert(key, QVariantMap({ { "level", levelName(t->shown) },
                                                { "text", t->c.text },
                                                { "key", t->c.key } }));
        }
    }
    const QString level = worst == Ok ? QStringLiteral("ok") : levelName(worst);
    const QString summary = shown.isEmpty() ? QString() : shown.first()->c.text;
    m_padState = worst == Error ? (errorUnseen ? 1 : 3) : worst == Warning ? 2 : 0;
    if (problems == m_problems && level == m_level && summary == m_summary && universes == m_universeProblems &&
        unseen == m_unseen && m_serial == m_publishedSerial)
        return;
    m_problems = problems;
    m_level = level;
    m_summary = summary;
    m_universeProblems = universes;
    m_unseen = unseen;
    m_publishedSerial = m_serial;
    emit changed();
}

void HealthMonitor::updateWatching(const Readings &r)
{
    int lost = 0;
    for (const Sample &s : std::as_const(m_samples))
        lost += sampleLost(s);
    QVariantMap watching({ { "universes", r.universesOut },
                           { "controllers", r.controllers },
                           { "networks", r.networks },
                           { "cpu", r.processCpu },
                           { "systemCpu", r.systemCpu },
                           { "lost", lost },
                           { "autosave", r.lastAutosave },
                           { "onBattery", r.onBattery },
                           { "batteryPercent", r.batteryPercent } });
    if (watching == m_watching)
        return;
    m_watching = watching;
    emit watchingChanged();
}

/*********************************************************************
 * The history
 *********************************************************************/

int HealthMonitor::addHistory(const Track &t)
{
    HistoryEntry e;
    e.id = m_nextHistoryId++;
    e.key = t.c.key;
    e.source = t.c.source;
    e.level = t.shown;
    e.text = t.c.text;
    e.publicText = t.c.publicText;
    e.startedAt = t.sinceWall;
    m_history.prepend(e);
    while (m_history.size() > HistorySize)
        m_history.removeLast();
    emit historyChanged();
    return e.id;
}

HealthMonitor::HistoryEntry *HealthMonitor::historyEntry(int id)
{
    for (HistoryEntry &e : m_history)
    {
        if (e.id == id)
            return &e;
    }
    return nullptr;
}

void HealthMonitor::endHistory(int id, qint64 endedAt)
{
    if (HistoryEntry *e = historyEntry(id))
    {
        e->endedAt = qMax(endedAt, e->startedAt);
        emit historyChanged();
    }
}

/*********************************************************************
 * Texts
 *********************************************************************/

int HealthMonitor::sampleLost(const Sample &sample)
{
    int dropped = 0;
    for (const int d : sample.drops)
        dropped = qMax(dropped, d);
    return int(qMin(qint64(sample.late) + dropped, qint64(1000000)));
}

QString HealthMonitor::universesText(QList<int> universes)
{
    std::sort(universes.begin(), universes.end());
    universes.erase(std::unique(universes.begin(), universes.end()), universes.end());
    switch (universes.size())
    {
    case 0:
        return tr("%1 universes").arg(0);
    case 1:
        return tr("Universe %1").arg(universes.at(0) + 1);
    case 2:
        return tr("Universes %1 and %2").arg(universes.at(0) + 1).arg(universes.at(1) + 1);
    case 3:
        return tr("Universes %1, %2 and %3").arg(universes.at(0) + 1).arg(universes.at(1) + 1).arg(universes.at(2) + 1);
    default:
        return tr("%1 universes").arg(universes.size());
    }
}

QString HealthMonitor::levelName(Level level)
{
    return level == Error ? QStringLiteral("error") : level == Warning ? QStringLiteral("warning") : QStringLiteral("ok");
}

QString HealthMonitor::durationText(qint64 ms)
{
    // (English: the log and the report)
    ms = qMax(qint64(0), ms);
    if (ms < 1000)
        return QStringLiteral("under 1 s");
    if (ms < 60000)
        return QStringLiteral("%1 s").arg(ms / 1000);
    if (ms < 3600000)
        return QStringLiteral("%1 min").arg(ms / 60000);
    return QStringLiteral("%1 h %2 min").arg(ms / 3600000).arg((ms % 3600000) / 60000);
}

QString HealthMonitor::firstSentence(const QString &text)
{
    const qsizetype end = text.indexOf(QLatin1String(". "));
    return end < 0 ? text : text.left(end + 1);
}

/*********************************************************************
 * The screenshots (--health)
 *********************************************************************/

void HealthMonitor::simulate(const QString &list)
{
    for (const QString &item : list.split(',', Qt::SkipEmptyParts))
    {
        const QString name = item.section(':', 0, 0).trimmed();
        const Level level = item.section(':', 1, 1).trimmed() == QLatin1String("warning") ? Warning : Error;
        Candidate c;
        c.key = QStringLiteral("report:") + name;
        c.level = level;
        const QString advice = tr("Close other programs or stop some effects.");
        if (name == QLatin1String("output"))
        {
            c.source = QStringLiteral("outputs");
            c.text = tr("%1 without interface").arg(universesText({ 0 }));
            c.detail = SetupProbes::tr("%1 is not connected: its universes go back to it by themselves when it is "
                                       "plugged in.").arg(QStringLiteral("DMX USB Open"));
            c.publicText = QStringLiteral("Universe 1: output waiting (DMX USB)");
            c.page = QStringLiteral("outputs");
            c.universes = { 0 };
            c.target = QVariantMap({ { "page", c.page }, { "view", "universes" }, { "universes", QVariantList({ 0 }) } });
        }
        else if (name == QLatin1String("network"))
        {
            const QString ip = QStringLiteral("192.168.1.10");
            c.source = QStringLiteral("network");
            c.text = SetupProbes::tr("Network %1 disconnected").arg(ip);
            c.remoteText = tr("Network disconnected");
            c.detail = SetupProbes::tr("The address %1 is on no network card of this computer any more.").arg(ip);
            c.publicText = QStringLiteral("Network address of universe 2 gone (ArtNet)");
            c.page = QStringLiteral("outputs");
            c.universes = { 1 };
            c.target = QVariantMap({ { "page", c.page }, { "view", "universes" }, { "universes", QVariantList({ 1 }) } });
        }
        else if (name == QLatin1String("controller"))
        {
            const QString model = QStringLiteral("APC mini mk2");
            c.source = QStringLiteral("controllers");
            c.text = tr("%1 disconnected").arg(model);
            c.detail = SetupProbes::tr("%n mapping(s) without their controller.", "", 35);
            c.publicText = QStringLiteral("Controller not connected (APC mini mk2)");
            c.page = QStringLiteral("mappings");
            c.target = QVariantMap({ { "page", c.page }, { "view", "devices" }, { "device", "MIDI|" + model } });
            c.selfTold = true;
        }
        else if (name == QLatin1String("timing"))
        {
            c.source = QStringLiteral("timing");
            c.text = tr("Late frames");
            c.detail = tr("%1 of %2 in the last 5 s").arg(18).arg(250) + QStringLiteral(". ") + advice;
            c.publicText = QStringLiteral("Late frames (7 %)");
        }
        else if (name == QLatin1String("cpu"))
        {
            c.source = QStringLiteral("cpu");
            c.level = Warning;
            c.text = tr("CPU at %1 %").arg(92);
            c.remoteText = tr("CPU at its limit");
            c.detail = tr("DMX Total Control %1 % · the whole computer %2 %.").arg(35).arg(92) + ' ' + advice;
            c.publicText = QStringLiteral("CPU busy");
        }
        else if (name == QLatin1String("engine"))
        {
            c.source = QStringLiteral("engine");
            c.text = tr("The output stands still");
            c.detail = tr("Universe %1 has produced no frames for %2 s.").arg(2).arg(3) + ' ' +
                       tr("Save the show and start the program again.");
            c.publicText = QStringLiteral("A universe stopped producing frames");
        }
        else if (name == QLatin1String("autosave"))
        {
            c.source = QStringLiteral("autosave");
            c.text = tr("Autosave failed");
            c.detail = tr("The changes not saved are not protected: save the show (Ctrl+S).");
            c.publicText = QStringLiteral("Autosave failed");
            c.page = QStringLiteral("options");
            c.target = QVariantMap({ { "page", c.page }, { "view", "autosave" } });
            c.selfTold = true;
        }
        else if (name == QLatin1String("battery"))
        {
            c.source = QStringLiteral("battery");
            c.text = level == Error ? tr("Battery at %1 %").arg(15) : tr("On battery");
            c.remoteText = level == Error ? tr("Battery low") : tr("On battery");
            c.detail = tr("Plug in the charger.");
            c.publicText = level == Error ? QStringLiteral("Battery low") : QStringLiteral("On battery");
            c.selfTold = true;
        }
        else if (name == QLatin1String("remote"))
        {
            c.source = QStringLiteral("remote");
            c.text = tr("Phone without network");
            c.detail = tr("The remote control has no network: the phones can't reach it.");
            c.publicText = QStringLiteral("Remote control without a network");
            c.page = QStringLiteral("options");
            c.target = QVariantMap({ { "page", c.page }, { "view", "remote" } });
        }
        else
        {
            qWarning("--health: unknown source %s", qPrintable(name));
            continue;
        }
        if (c.remoteText.isEmpty())
            c.remoteText = c.text;
        m_reports.insert(c.key, c);
    }
    tick();
}
