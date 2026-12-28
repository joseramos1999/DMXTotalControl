/*
  DMX Total Control
  setupprobes.cpp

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

#include <QHostAddress>
#include <QFileInfo>
#include <QPointer>
#include <QLocale>
#include <QMap>

#include <algorithm>
#include <climits>

#include "setupprobes.h"
#include "controlmapper.h"
#include "iomanager.h"
#include "dtccore.h"
#include "inputoutputmap.h"
#include "outputpatch.h"
#include "inputpatch.h"
#include "qlcioplugin.h"
#include "fixture.h"
#include "doc.h"
// (Parte 2 · 6: the content of the show)
#include "patchmanager.h"
#include "zonemanager.h"
#include "zone.h"
#include "programmer.h"
#include "fixturegroup.h"
#include "function.h"
#include "fxscene.h"
#include "qlcchannel.h"
#include "qlcfixturemode.h"
#include "qlcfixturedef.h"
#include "universe.h"

/*********************************************************************
 * Target, action, problem
 *********************************************************************/

QVariantMap SetupTarget::toMap() const
{
    QVariantList idList, universeList;
    for (quint32 id : ids)
        idList.append(id);
    for (int universe : universes)
        universeList.append(universe);
    return { { "page", page }, { "view", view }, { "ids", idList }, { "universes", universeList },
             { "device", device }, { "functionId", functionId }, { "mappingId", mappingId },
             { "manufacturer", manufacturer }, { "model", model } };
}

QVariantMap SetupAction::toMap() const
{
    return { { "id", id }, { "text", text }, { "value", value } };
}

QString SetupProblem::severityName(Severity severity)
{
    switch (severity)
    {
        case Grave:
            return QStringLiteral("grave");
        case Info:
            return QStringLiteral("info");
        case Warning:
        default:
            return QStringLiteral("warning");
    }
}

QVariantMap SetupProblem::toMap() const
{
    QVariantList actionList;
    for (const SetupAction &action : actions)
        actionList.append(action.toMap());
    return { { "key", key }, { "kind", kind }, { "severity", severityName(severity) },
             { "environment", environment }, { "area", area }, { "title", title }, { "detail", detail },
             { "publicText", publicText }, { "count", count }, { "target", target.toMap() },
             { "actions", actionList }, { "ignorable", ignorable } };
}

/*********************************************************************
 * Kinds and keys
 *********************************************************************/

const char *const SetupProbes::OutputNone = "output.none";
const char *const SetupProbes::OutputWaiting = "output.waiting";
const char *const SetupProbes::OutputOpenFailed = "output.openFailed";
const char *const SetupProbes::OutputMissing = "output.missing";
const char *const SetupProbes::NetworkDown = "network.down";
const char *const SetupProbes::ControllerMissing = "controller.missing";
const char *const SetupProbes::ControllerDisabled = "controller.disabled";
const char *const SetupProbes::ControllerOpenFailed = "controller.openFailed";
const char *const SetupProbes::ControllerReopening = "controller.reopening";
// (w6fix)
const char *const SetupProbes::ControllerLeds = "controller.leds";
const char *const SetupProbes::FixturesStandIn = "fixtures.standIn";
const char *const SetupProbes::FixturesNotLoaded = "fixtures.notLoaded";
// (Parte 2 · 6)
const char *const SetupProbes::FilesMissing = "files.missing";
const char *const SetupProbes::PlanOutside = "plan.outside";
const char *const SetupProbes::PlanSameSpot = "plan.sameSpot";
const char *const SetupProbes::PlanAutoPlaced = "plan.autoPlaced";
const char *const SetupProbes::ChannelsMisread = "channels.misread";
const char *const SetupProbes::FollowGuessed = "follow.guessed";
const char *const SetupProbes::NamesFixtures = "names.fixtures";
const char *const SetupProbes::NamesGroups = "names.groups";
const char *const SetupProbes::NamesScenes = "names.scenes";
const char *const SetupProbes::NamesLiveGroups = "names.liveGroups";
const char *const SetupProbes::MappingsDead = "mappings.dead";
const char *const SetupProbes::GdtfNewer = "gdtf.newer";
const char *const SetupProbes::FixturesStandInImport = "fixtures.standInImport";

const char *const SetupProbes::AreaOutputs = "outputs";
const char *const SetupProbes::AreaNetwork = "network";
const char *const SetupProbes::AreaControllers = "controllers";
const char *const SetupProbes::AreaFixtures = "fixtures";
const char *const SetupProbes::AreaFiles = "files";
const char *const SetupProbes::AreaPlan = "plan";
const char *const SetupProbes::AreaFollow = "follow";
const char *const SetupProbes::AreaChannels = "channels";
const char *const SetupProbes::AreaNames = "names";
const char *const SetupProbes::AreaMappings = "mappings";
const char *const SetupProbes::AreaGdtf = "gdtf";

QString SetupProbes::key(const QString &kind, const QString &subject)
{
    return subject.isEmpty() ? kind : kind + ':' + subject;
}

QString SetupProbes::outputNoneKey(const QList<int> &universes)
{
    return key(OutputNone, universesKey(universes));
}

QString SetupProbes::outputWaitingKey(const QString &plugin, const QString &name)
{
    return key(OutputWaiting, plugin + '|' + name);
}

QString SetupProbes::outputOpenFailedKey(const QString &plugin, const QString &name)
{
    return key(OutputOpenFailed, plugin + '|' + name);
}

QString SetupProbes::outputMissingKey(const QString &plugin, const QString &name)
{
    return key(OutputMissing, plugin + '/' + name);
}

QString SetupProbes::networkDownKey(const QString &address)
{
    return key(NetworkDown, address);
}

QString SetupProbes::controllerMissingKey(const QString &deviceKey)
{
    return key(ControllerMissing, deviceKey);
}

QString SetupProbes::controllerDisabledKey(const QString &deviceKey)
{
    return key(ControllerDisabled, deviceKey);
}

QString SetupProbes::controllerOpenFailedKey(const QString &deviceKey)
{
    return key(ControllerOpenFailed, deviceKey);
}

QString SetupProbes::controllerReopeningKey(const QString &deviceKey)
{
    return key(ControllerReopening, deviceKey);
}

QString SetupProbes::controllerLedsKey(const QString &deviceKey)
{
    return key(ControllerLeds, deviceKey);
}

QString SetupProbes::fixturesStandInKey(const QString &manufacturer, const QString &model, const QString &mode)
{
    return key(FixturesStandIn, manufacturer + '/' + model + '/' + mode);
}

QString SetupProbes::fixturesNotLoadedKey()
{
    return key(FixturesNotLoaded);
}

QString SetupProbes::kindOf(const QString &key)
{
    const int colon = int(key.indexOf(':'));
    return colon < 0 ? key : key.left(colon);
}

/** $universes (0-based) as 1-based runs: a run of three or more as
 *  "first$dash last", two as two numbers */
static QString universeRuns(QList<int> universes, const QString &separator, const QString &dash)
{
    std::sort(universes.begin(), universes.end());
    universes.erase(std::unique(universes.begin(), universes.end()), universes.end());
    QStringList parts;
    for (int i = 0; i < universes.size();)
    {
        int j = i;
        while (j + 1 < universes.size() && universes.at(j + 1) == universes.at(j) + 1)
            j++;
        if (j - i >= 2)
        {
            parts.append(QString::number(universes.at(i) + 1) + dash + QString::number(universes.at(j) + 1));
        }
        else
        {
            for (int k = i; k <= j; k++)
                parts.append(QString::number(universes.at(k) + 1));
        }
        i = j + 1;
    }
    return parts.join(separator);
}

QString SetupProbes::universesKey(QList<int> universes)
{
    return universeRuns(universes, QStringLiteral(","), QStringLiteral("-"));
}

QString SetupProbes::universesText(QList<int> universes)
{
    return universeRuns(universes, QStringLiteral(", "), QString(QChar(0x2013)));
}

/*********************************************************************
 * Helpers
 *********************************************************************/

namespace
{

/** "Universe 3", "Universes 1-8": for the public texts (English, numbers
 *  only) */
QString publicUniverses(const QList<int> &universes)
{
    QList<int> unique = universes;
    std::sort(unique.begin(), unique.end());
    unique.erase(std::unique(unique.begin(), unique.end()), unique.end());
    return QString(unique.size() == 1 ? "Universe %1" : "Universes %1")
            .arg(universeRuns(unique, QStringLiteral(", "), QStringLiteral("-")));
}

/** The kind of device of a plugin, as ControlMapper says it */
QString kindOfPlugin(const QString &plugin)
{
    if (plugin.contains("MIDI", Qt::CaseInsensitive))
        return QStringLiteral("midi");
    if (plugin.contains("OSC", Qt::CaseInsensitive))
        return QStringLiteral("osc");
    return QStringLiteral("dmx");
}

/** What a controller is in a public text: the model of a known controller
 *  (not private: «APC mini mk2»), else its kind, never its own name (it can
 *  carry a serial number or an address) */
QString publicController(const SetupControllerState &state)
{
    const QString controller = ControlMapper::controllerOf(state.name);
    if (controller == QLatin1String("apcmini2"))
        return QStringLiteral("APC mini mk2");
    if (controller == QLatin1String("apcmini"))
        return QStringLiteral("APC mini");
    if (controller == QLatin1String("apc40mk2"))
        return QStringLiteral("APC40 mkII");
    if (controller == QLatin1String("smcpad"))
        return QStringLiteral("SMC-PAD");
    if (state.kind == QLatin1String("osc"))
        return QStringLiteral("OSC");
    if (state.kind == QLatin1String("midi"))
        return QStringLiteral("MIDI");
    return QStringLiteral("DMX input");
}

int sumOver(const QHash<int, int> &perUniverse, const QList<int> &universes)
{
    int sum = 0;
    for (int universe : universes)
        sum += perUniverse.value(universe);
    return sum;
}

SetupAction action(const QString &id, const QString &text, const QVariant &value = QVariant())
{
    SetupAction a;
    a.id = id;
    a.text = text;
    a.value = value;
    return a;
}

SetupProblem environmentProblem(const QString &kind, const QString &key, const QString &area)
{
    SetupProblem problem;
    problem.kind = kind;
    problem.key = key;
    problem.area = area;
    problem.environment = true;
    problem.ignorable = false;
    return problem;
}

/** Outputs of one kind on one line, their universes together */
struct OutputGroup
{
    QString kind;
    QString plugin;
    QString name;
    QList<int> universes;
    bool network = false;
    bool pluginMissing = false;
    /** The name is the line number (it isn't known) */
    bool byNumber = false;
    int line = -1;
    /** (a request) the line it fell back on, as its patch knows it */
    QString now;
};

} // namespace

QHash<int, int> SetupProbes::fixturesPerUniverse(Doc *doc)
{
    QHash<int, int> counts;
    if (doc == nullptr)
        return counts;
    for (Fixture *fixture : doc->fixtures())
    {
        const quint32 first = fixture->universe();
        if (first == UINT_MAX)
            continue;
        // (as IOManager::universeUse(): one going on into the next one too)
        const quint32 last = qMax(first, (fixture->universeAddress() + qMax(fixture->channels(), quint32(1)) - 1) >> 9);
        const quint32 span = qMin(last - first, quint32(63));
        for (quint32 i = 0; i <= span; i++)
            counts[int(first + i)]++;
    }
    return counts;
}

QHash<QString, int> SetupProbes::mappingsPerDevice(ControlMapper *mapper)
{
    // (the GUI thread only: the pilot asks every second, the mappings
    // change rarely; describing them all, as mappings() does, isn't free)
    static QPointer<ControlMapper> s_mapper;
    static int s_revision = -1;
    static QHash<QString, int> s_counts;
    if (mapper == nullptr)
        return QHash<QString, int>();
    if (s_mapper == mapper && s_revision == mapper->revision())
        return s_counts;

    QHash<QString, int> counts;
    for (const QVariant &v : mapper->mappings())
    {
        const QVariantMap m = v.toMap();
        const QString device = m.value("device").toString();
        // (any device, and the keys of the keyboard: no device to miss)
        if (device.isEmpty() || m.value("source").toString() == QLatin1String("key"))
            continue;
        counts[device]++;
    }
    s_mapper = mapper;
    s_revision = mapper->revision();
    s_counts = counts;
    return counts;
}

/*********************************************************************
 * Outputs
 *********************************************************************/

QList<SetupProblem> SetupProbes::outputs(Doc *doc, const QList<RequestedOutput> &requested,
                                         const NetworkWatcher::Snapshot &snapshot, const NetworkWatcher *watcher)
{
    QList<SetupProblem> problems;
    if (doc == nullptr)
        return problems;
    InputOutputMap *io = doc->inputOutputMap();
    const quint32 count = io->universesCount();
    const QHash<int, int> fixtures = fixturesPerUniverse(doc);

    QList<OutputGroup> groups;
    QHash<QString, int> groupOf;
    auto add = [&groups, &groupOf](const OutputGroup &output, int universe) {
        const QString id = output.kind + '\n' + output.plugin + '\n' + output.name;
        auto it = groupOf.constFind(id);
        if (it == groupOf.constEnd())
        {
            groupOf.insert(id, int(groups.size()));
            groups.append(output);
            groups.last().universes.append(universe);
        }
        else if (groups[*it].universes.contains(universe) == false)
        {
            groups[*it].universes.append(universe);
        }
    };

    // what the show asked for and didn't get (its plugin not installed: no
    // patch at all; a line it fell back to by number)
    QSet<int> asked;
    // (Parte 2 · 6: the patch a request fell back on is that request's row,
    // never a second one)
    QSet<const OutputPatch *> fallbacks;
    for (const RequestedOutput &r : requested)
    {
        if (r.universe < 0 || quint32(r.universe) >= count || r.plugin.isEmpty())
            continue;
        OutputGroup output;
        output.kind = OutputMissing;
        output.plugin = r.plugin;
        output.name = r.name.isEmpty() ? QString('#') : r.name;
        output.pluginMissing = r.pluginMissing;
        output.now = r.now;
        output.byNumber = r.name.isEmpty();
        add(output, r.universe);
        asked.insert(r.universe);
        // (w6fix: one whose plugin is missing made no patch: the one at its
        // place is the next output of the show, its own row)
        Universe *universe = r.pluginMissing ? nullptr : io->universe(quint32(r.universe));
        if (universe != nullptr)
        {
            if (const OutputPatch *fallback = universe->fallbackOutputPatch(r.index))
                fallbacks.insert(fallback);
        }
    }

    QList<int> none;
    for (quint32 u = 0; u < count; u++)
    {
        bool patched = false;
        for (int i = 0; i < io->outputPatchesCount(u); i++)
        {
            OutputPatch *patch = io->outputPatch(u, i);
            if (patch == nullptr || patch->isPatched() == false)
                continue;
            patched = true;
            if (fallbacks.contains(patch))
                continue;
            OutputGroup output;
            output.plugin = patch->pluginName();
            output.name = patch->lineName();
            output.network = NetworkWatcher::isNetworkPlugin(patch->plugin());
            // (its name, remembered: never the plugin's lines)
            if (patch->lineGone())
            {
                output.kind = OutputWaiting;
            }
            else if (output.name.isEmpty())
            {
                // a line number the plugin doesn't have (a show of another
                // computer, a plugin without lines by name)
                output.kind = OutputMissing;
                output.byNumber = true;
                output.line = int(patch->output());
                output.name = '#' + QString::number(patch->output() + 1);
            }
            else if (patch->isOpen() == false)
            {
                output.kind = OutputOpenFailed;
            }
            else
            {
                continue;
            }
            add(output, int(u));
        }
        if (patched == false && fixtures.value(int(u)) > 0 && asked.contains(int(u)) == false)
            none.append(int(u));
    }

    const SetupAction goOutputs = action(QStringLiteral("show"), tr("Go to Outputs"));

    if (none.isEmpty() == false)
    {
        SetupProblem problem = environmentProblem(OutputNone, outputNoneKey(none), AreaOutputs);
        const int used = sumOver(fixtures, none);
        problem.severity = SetupProblem::Grave;
        problem.count = used;
        problem.title = none.size() == 1 ? tr("Universe %1 has no output").arg(universesText(none))
                                         : tr("Universes %1 have no output").arg(universesText(none));
        problem.detail = tr("%n fixture(s) go out through no interface.", "", used);
        problem.publicText = publicUniverses(none) + ": no output";
        problem.target.page = QStringLiteral("outputs");
        problem.target.view = QStringLiteral("universes");
        problem.target.universes = none;
        problem.actions.append(goOutputs);
        problems.append(problem);
    }

    for (OutputGroup &output : groups)
    {
        std::sort(output.universes.begin(), output.universes.end());
        const int used = sumOver(fixtures, output.universes);
        const bool one = output.universes.size() == 1;
        const QString universes = universesText(output.universes);
        SetupProblem problem;
        // (after «Go to Outputs»)
        QList<SetupAction> offers;
        if (output.kind == QLatin1String(OutputWaiting))
        {
            problem = environmentProblem(output.kind, outputWaitingKey(output.plugin, output.name), AreaOutputs);
            problem.title = one ? tr("Universe %1 waiting for %2").arg(universes, output.name)
                                : tr("Universes %1 waiting for %2").arg(universes, output.name);
            problem.detail = output.network
                    ? tr("The address %1 is on no network card of this computer: its universes go back "
                         "to it by themselves when a card gets it.").arg(output.name)
                    : tr("%1 is not connected: its universes go back to it by themselves when it is "
                         "plugged in.").arg(output.name);
            problem.publicText = QString("%1: output waiting (%2)").arg(publicUniverses(output.universes), output.plugin);

            // a network address not on this computer (a venue whose network
            // gave the card another address, a backup laptop): another one
            // of this computer, with one click for all its universes; never
            // used by itself
            bool there = false;
            for (const NetworkWatcher::Address &a : snapshot)
                there = there || a.ip == output.name;
            if (output.network && snapshot.isEmpty() == false && there == false)
            {
                const QHostAddress linkLocal(QStringLiteral("169.254.0.0"));
                auto usable = [&output, &linkLocal](const NetworkWatcher::Address &a) {
                    return a.up && a.ip != output.name && NetworkWatcher::isWatchable(a.ip) &&
                           QHostAddress(a.ip).isInSubnet(linkLocal, 16) == false;
                };
                // its card, seen with it (now or on an earlier start), has
                // another address now
                QString other;
                const QString card = watcher != nullptr ? watcher->interfaceOf(output.name) : QString();
                for (const NetworkWatcher::Address &a : snapshot)
                {
                    if (card.isEmpty() == false && a.interfaceId == card && usable(a))
                    {
                        other = a.ip;
                        break;
                    }
                }
                if (other.isEmpty() == false)
                {
                    problem.detail += ' ' + tr("The card has %1 now: use that address.").arg(other);
                    offers.append(action(QStringLiteral("useAddress"), tr("Use %1").arg(other),
                                         QVariantMap({ { "from", output.name }, { "to", other } })));
                }
                else
                {
                    // never seen here: the ones that are up to choose from
                    // (the same network first; never one guessed: the Wi-Fi
                    // of the venue can be on the same network)
                    QStringList sameNetwork, others;
                    const QHostAddress waited(output.name);
                    for (const NetworkWatcher::Address &a : snapshot)
                    {
                        if (usable(a) == false || sameNetwork.contains(a.ip) || others.contains(a.ip))
                            continue;
                        (QHostAddress(a.ip).isInSubnet(waited, 24) ? sameNetwork : others).append(a.ip);
                    }
                    const QStringList choices = (sameNetwork + others).mid(0, 6);
                    if (choices.isEmpty() == false)
                        offers.append(action(QStringLiteral("chooseAddress"), tr("Use another address…"),
                                             QVariantMap({ { "from", output.name }, { "addresses", choices } })));
                }
            }
        }
        else if (output.kind == QLatin1String(OutputOpenFailed))
        {
            problem = environmentProblem(output.kind, outputOpenFailedKey(output.plugin, output.name), AreaOutputs);
            problem.title = one ? tr("Universe %1: %2 doesn't open").arg(universes, output.name)
                                : tr("Universes %1: %2 doesn't open").arg(universes, output.name);
            problem.detail = tr("%1 is there but doesn't open: another program may be using it.").arg(output.name);
            problem.publicText = QString("%1: output doesn't open (%2)").arg(publicUniverses(output.universes), output.plugin);
        }
        else
        {
            problem = environmentProblem(output.kind, outputMissingKey(output.plugin, output.name), AreaOutputs);
            problem.title = one ? tr("Universe %1 without the output of the show").arg(universes)
                                : tr("Universes %1 without the output of the show").arg(universes);
            // (w6fix: one universe or several, as the title)
            if (output.byNumber && output.line >= 0)
                problem.detail = (one ? tr("Its output is line %1 of %2, which this computer doesn't have.")
                                      : tr("Their output is line %1 of %2, which this computer doesn't have."))
                                 .arg(output.line + 1).arg(output.plugin);
            else if (output.pluginMissing)
                problem.detail = (one ? tr("The show sends it through %1, which is not installed.")
                                      : tr("The show sends them through %1, which is not installed."))
                                 .arg(output.plugin);
            else if (output.byNumber)
                problem.detail = (one ? tr("The show sends it through a line of %1 this computer doesn't have.")
                                      : tr("The show sends them through a line of %1 this computer doesn't have."))
                                 .arg(output.plugin);
            else
                problem.detail = (one ? tr("The show sends it through %1 — %2, which is not on this computer.")
                                      : tr("The show sends them through %1 — %2, which is not on this computer."))
                                 .arg(output.plugin, output.name);
            // (Parte 2 · 6: where it goes now: a line that took its number,
            // maybe another interface; Save keeps the one the show had)
            if (output.pluginMissing == false && output.now.isEmpty() == false)
                problem.detail += ' ' + (one ? tr("Now it goes out through %1 — %2: check that it is the right one.")
                                             : tr("Now they go out through %1 — %2: check that it is the right one."))
                                        .arg(output.plugin, output.now);
            else if (output.pluginMissing == false)
                problem.detail += ' ' + tr("Now: not connected.");
            problem.publicText = QString("%1: output of the show missing (%2)").arg(publicUniverses(output.universes), output.plugin);
        }
        // (a universe nothing is patched in: a risk, not a loss)
        problem.severity = used > 0 ? SetupProblem::Grave : SetupProblem::Warning;
        if (used == 0)
            problem.detail += ' ' + tr("No fixture uses them.");
        problem.count = used;
        problem.target.page = QStringLiteral("outputs");
        problem.target.view = QStringLiteral("universes");
        problem.target.universes = output.universes;
        problem.stillSent = std::all_of(output.universes.constBegin(), output.universes.constEnd(), [io](int u) {
            for (int i = 0; i < io->outputPatchesCount(quint32(u)); i++)
                if (io->outputPatch(quint32(u), i)->isOpen())
                    return true;
            return false;
        });
        problem.actions.append(goOutputs);
        problem.actions += offers;
        problems.append(problem);
    }
    return problems;
}

/*********************************************************************
 * Network
 *********************************************************************/

QList<SetupProblem> SetupProbes::network(Doc *doc, const NetworkWatcher::Snapshot &snapshot,
                                         const QHash<QString, int> &mappings, const NetworkWatcher *watcher)
{
    QList<SetupProblem> problems;
    // (not read yet: a computer always has at least its loopback)
    if (doc == nullptr || snapshot.isEmpty())
        return problems;
    InputOutputMap *io = doc->inputOutputMap();
    const QHash<int, int> fixtures = fixturesPerUniverse(doc);

    struct Use
    {
        QList<int> universes;
        QStringList devices;
        QStringList plugins;
    };
    // (by address, in its order)
    QMap<QString, Use> uses;
    auto watched = [](QLCIOPlugin *plugin, const QString &line, bool gone) {
        // (one a patch waits for is output.waiting: one row, never two)
        return gone == false && NetworkWatcher::isNetworkPlugin(plugin) && NetworkWatcher::isWatchable(line);
    };
    auto note = [&uses](const QString &ip, const QString &plugin) -> Use & {
        Use &use = uses[ip];
        if (use.plugins.contains(plugin) == false)
            use.plugins.append(plugin);
        return use;
    };

    for (quint32 u = 0; u < io->universesCount(); u++)
    {
        for (int i = 0; i < io->outputPatchesCount(u); i++)
        {
            OutputPatch *patch = io->outputPatch(u, i);
            if (patch == nullptr || patch->isPatched() == false ||
                watched(patch->plugin(), patch->lineName(), patch->lineGone()) == false)
                continue;
            Use &use = note(patch->lineName(), patch->pluginName());
            if (use.universes.contains(int(u)) == false)
                use.universes.append(int(u));
        }

        // a device that receives (OSC) or gets its LEDs through it
        InputPatch *input = io->inputPatch(u);
        QString device;
        if (input != nullptr && input->plugin() != nullptr && input->isPatched() && input->lineName().isEmpty() == false)
            device = input->pluginName() + '|' + input->lineName();
        if (device.isEmpty() == false && watched(input->plugin(), input->lineName(), input->lineGone()))
        {
            Use &use = note(input->lineName(), input->pluginName());
            if (use.devices.contains(device) == false)
                use.devices.append(device);
        }
        OutputPatch *feedback = io->feedbackPatch(u);
        if (feedback != nullptr && feedback->isPatched() &&
            watched(feedback->plugin(), feedback->lineName(), feedback->lineGone()))
        {
            Use &use = note(feedback->lineName(), feedback->pluginName());
            if (device.isEmpty() == false && use.devices.contains(device) == false)
                use.devices.append(device);
        }
    }

    QHash<QString, NetworkWatcher::Address> here;
    for (const NetworkWatcher::Address &a : snapshot)
        here.insert(a.ip, a);
    const QHostAddress linkLocal(QStringLiteral("169.254.0.0"));

    for (auto it = uses.constBegin(); it != uses.constEnd(); ++it)
    {
        const QString &ip = it.key();
        const Use &use = it.value();
        const auto found = here.constFind(ip);
        if (found != here.constEnd() && found->up)
            continue;
        const bool gone = found == here.constEnd();

        int used = sumOver(fixtures, use.universes);
        int mapped = 0;
        for (const QString &device : use.devices)
            mapped += mappings.value(device);

        SetupProblem problem = environmentProblem(NetworkDown, networkDownKey(ip), AreaNetwork);
        problem.severity = used + mapped > 0 ? SetupProblem::Grave : SetupProblem::Warning;
        problem.count = used + mapped;
        problem.title = tr("Network %1 disconnected").arg(ip);
        QStringList detail;
        detail.append(gone ? tr("The address %1 is on no network card of this computer any more.").arg(ip)
                           : tr("The network card «%1» has no connection: check its cable or the Wi-Fi.")
                             .arg(found->interfaceName));
        QList<int> universes = use.universes;
        std::sort(universes.begin(), universes.end());
        if (universes.isEmpty() == false)
            detail.append(universes.size() == 1 ? tr("It is the output of universe %1.").arg(universesText(universes))
                                                : tr("It is the output of universes %1.").arg(universesText(universes)));
        if (mapped > 0)
            detail.append(tr("%n mapping(s) receive through it.", "", mapped));

        // the same card with another address now (the network gave it one):
        // offered, never used by itself
        QString other;
        const QString card = gone && watcher != nullptr ? watcher->interfaceOf(ip) : QString();
        if (card.isEmpty() == false)
        {
            for (const NetworkWatcher::Address &a : snapshot)
            {
                if (a.interfaceId != card || a.ip == ip || QHostAddress(a.ip).isInSubnet(linkLocal, 16))
                    continue;
                if (a.up)
                {
                    other = a.ip;
                    break;
                }
                if (other.isEmpty())
                    other = a.ip;
            }
        }
        if (other.isEmpty() == false)
            detail.append(tr("The card has %1 now: use that address.").arg(other));
        problem.detail = detail.join(' ');

        const QString plugins = use.plugins.join(", ");
        const QString what = universes.isEmpty() ? QStringLiteral("an input") : publicUniverses(universes).toLower();
        problem.publicText = gone ? QString("Network address of %1 gone (%2)").arg(what, plugins)
                                  : QString("Network card of %1 without connection (%2)").arg(what, plugins);

        if (universes.isEmpty() == false)
        {
            problem.target.page = QStringLiteral("outputs");
            problem.target.view = QStringLiteral("universes");
            problem.target.universes = universes;
            problem.actions.append(action(QStringLiteral("show"), tr("Go to Outputs")));
            if (other.isEmpty() == false)
                problem.actions.append(action(QStringLiteral("useAddress"), tr("Use %1").arg(other),
                                              QVariantMap({ { "from", ip }, { "to", other } })));
        }
        else
        {
            problem.target.page = QStringLiteral("mappings");
            problem.target.view = QStringLiteral("devices");
            problem.target.device = use.devices.value(0);
            problem.actions.append(action(QStringLiteral("show"), tr("Go to Mappings")));
        }
        problems.append(problem);
    }
    return problems;
}

/*********************************************************************
 * Controllers
 *********************************************************************/

QList<SetupControllerState> SetupProbes::controllerStates(ControlMapper *mapper, InputOutputMap *io,
                                                          const QVariantList *presentDevices)
{
    // Item 4 («Los controladores MIDI se reconectan solos»): the devices
    // enabled as ControlMapper::deviceStates() says them, the one source of
    // the pilot and of «Revisar» (from the patches only: the devices that
    // went, those that don't open, those that use a port of another name)
    QList<SetupControllerState> states;
    if (io == nullptr || mapper == nullptr)
        return states;
    const QHash<QString, int> mappings = mappingsPerDevice(mapper);

    // the devices enabled: their input patch (and their LEDs)
    QSet<QString> enabled;
    for (const QVariant &v : mapper->deviceStates())
    {
        const QVariantMap device = v.toMap();
        SetupControllerState state;
        state.key = device.value("key").toString();
        state.name = device.value("name").toString();
        if (state.key.isEmpty() || enabled.contains(state.key))
            continue;
        enabled.insert(state.key);
        state.kind = device.value("kind").toString();
        state.universe = device.value("universe", -1).toInt();
        state.mappings = mappings.value(state.key);
        state.state = device.value("state").toString();
        state.reason = device.value("reason").toString();
        state.watched = device.value("watched").toBool();
        states.append(state);
    }

    // the devices of the mappings that aren't enabled: there or not, only
    // when the lines of the plugins were read (on demand)
    if (presentDevices == nullptr)
        return states;
    QSet<QString> present;
    for (const QVariant &v : *presentDevices)
    {
        const QVariantMap device = v.toMap();
        // (item 4 lists a device that is waiting too: not there)
        if (device.value("waiting").toBool() == false)
            present.insert(device.value("key").toString());
    }
    QStringList keys = mappings.keys();
    std::sort(keys.begin(), keys.end());
    for (const QString &key : std::as_const(keys))
    {
        if (enabled.contains(key))
            continue;
        SetupControllerState state;
        state.key = key;
        state.name = key.section('|', 1);
        state.kind = kindOfPlugin(key.section('|', 0, 0));
        state.mappings = mappings.value(key);
        state.state = present.contains(key) ? QStringLiteral("disabled") : QStringLiteral("absent");
        state.watched = mapper->findsPortsByItself(key.section('|', 0, 0));
        states.append(state);
    }
    return states;
}

QList<SetupProblem> SetupProbes::controllers(const QList<SetupControllerState> &states)
{
    QList<SetupProblem> problems;
    for (const SetupControllerState &state : states)
    {
        // (a device nothing is mapped on can't fail the show)
        if (state.mappings <= 0 || state.state == QLatin1String("ok"))
            continue;
        const QString model = publicController(state);
        SetupProblem problem;
        if (state.state == QLatin1String("gone") || state.state == QLatin1String("absent"))
        {
            problem = environmentProblem(ControllerMissing, controllerMissingKey(state.key), AreaControllers);
            problem.severity = SetupProblem::Grave;
            problem.title = tr("%1 is not connected").arg(state.name);
            problem.detail = tr("%n mapping(s) without their controller.", "", state.mappings);
            // (Parte 2 · 6: a MIDI plugin that reads its list once, at the
            // start; item 4: the one of Windows finds a controller plugged in
            // by itself, state.watched)
            if (state.kind == QLatin1String("midi") && state.state == QLatin1String("absent") && state.watched == false)
                problem.detail += ' ' + tr("The list of MIDI devices is the one of the start of the program: "
                                           "plug it in and start the program again.");
            problem.publicText = QString("Controller not connected (%1)").arg(model);
        }
        else if (state.state == QLatin1String("disabled"))
        {
            problem = environmentProblem(ControllerDisabled, controllerDisabledKey(state.key), AreaControllers);
            problem.severity = SetupProblem::Grave;
            problem.title = tr("%1 is connected but not enabled").arg(state.name);
            problem.detail = tr("Its %n mapping(s) do nothing.", "", state.mappings);
            problem.publicText = QString("Controller not enabled (%1)").arg(model);
        }
        // (Parte 2 · 5, w5fix: item 4's deviceStates() may name it
        // "openFailed": the same state, never dropped without a word)
        else if (state.state == QLatin1String("failed") || state.state == QLatin1String("openFailed"))
        {
            problem = environmentProblem(ControllerOpenFailed, controllerOpenFailedKey(state.key), AreaControllers);
            problem.severity = SetupProblem::Grave;
            problem.title = tr("%1 doesn't open").arg(state.name);
            const bool leds = state.reason == QLatin1String("leds");
            problem.detail = leds ? tr("Its LEDs don't open: another program may be using its output.")
                                  : tr("It is connected but doesn't open: another program may be using it.");
            problem.publicText = QString(leds ? "Controller LEDs don't open (%1)" : "Controller doesn't open (%1)").arg(model);
        }
        else if (state.state == QLatin1String("reopening"))
        {
            problem = environmentProblem(ControllerReopening, controllerReopeningKey(state.key), AreaControllers);
            problem.severity = SetupProblem::Warning;
            problem.title = tr("Reconnecting %1…").arg(state.name);
            problem.detail = tr("Its mappings work again in a moment.");
            problem.publicText = QString("Controller reconnecting (%1)").arg(model);
        }
        else
        {
            continue;
        }
        problem.count = state.mappings;
        problem.target.page = QStringLiteral("mappings");
        problem.target.view = QStringLiteral("devices");
        problem.target.device = state.key;
        if (state.universe >= 0)
            problem.target.universes = { state.universe };
        problem.actions.append(action(QStringLiteral("show"), tr("Go to Mappings")));
        if (problem.kind == QLatin1String(ControllerDisabled))
            problem.actions.append(action(QStringLiteral("enable"), tr("Enable"), state.key));
        problems.append(problem);
    }
    return problems;
}

/*********************************************************************
 * Parte 2 · 6: what the show asked for, the fixtures of the file, its
 * files, its content
 *********************************************************************/

bool SetupProbes::isContentKind(const QString &kind)
{
    static const QSet<QString> kinds({ PlanOutside, PlanSameSpot, ChannelsMisread, FollowGuessed, NamesFixtures,
                                       NamesGroups, NamesScenes, NamesLiveGroups, MappingsDead, GdtfNewer,
                                       FixturesStandInImport });
    return kinds.contains(kind);
}

QString SetupProbes::idsKey(QList<quint32> ids)
{
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    QStringList parts;
    for (quint32 id : std::as_const(ids))
        parts.append(QString::number(id));
    return parts.join(',');
}

QString SetupProbes::namesText(const QStringList &names)
{
    const int shown = 5;
    QString text = QStringList(names.mid(0, shown)).join(QStringLiteral(", "));
    if (names.size() > shown)
        text += ' ' + tr("and %n more", "", int(names.size()) - shown);
    return text;
}

namespace
{

/** A problem of the content of the show: «Está bien así» can mark it */
SetupProblem contentProblem(const QString &kind, const QString &key, const QString &area, SetupProblem::Severity severity)
{
    SetupProblem problem;
    problem.kind = kind;
    problem.key = key;
    problem.area = area;
    problem.severity = severity;
    problem.environment = false;
    problem.ignorable = SetupProbes::isContentKind(kind);
    return problem;
}

/** The fixtures $ids by id, with their names */
QStringList fixtureNames(Doc *doc, const QList<quint32> &ids)
{
    QStringList names;
    for (quint32 id : ids)
    {
        if (const Fixture *fxi = doc->fixture(id))
            names.append(fxi->name());
    }
    return names;
}

/** The fixtures of $doc, by id */
QList<Fixture *> sortedFixtures(Doc *doc)
{
    QList<Fixture *> fixtures = doc->fixtures();
    std::sort(fixtures.begin(), fixtures.end(), [](const Fixture *a, const Fixture *b) { return a->id() < b->id(); });
    return fixtures;
}

/** A generic dimmer of the engine (what a missing type becomes) */
bool isGenericDimmer(const Fixture *fxi)
{
    const QLCFixtureDef *def = fxi->fixtureDef();
    return def == nullptr || (def->manufacturer() == KXMLFixtureGeneric && def->model() == KXMLFixtureGeneric);
}

/** A name as names compare: trimmed, its spaces as one, case aside */
QString foldedName(const QString &name)
{
    return name.simplified().toCaseFolded();
}

} // namespace

QList<SetupProbes::RequestedOutput> SetupProbes::requestedOutputs(InputOutputMap *io)
{
    QList<RequestedOutput> list;
    if (io == nullptr)
        return list;
    for (const InputOutputMap::UnmatchedPatch &patch : io->unmatchedPatches())
    {
        if (patch.role != InputOutputMap::UnmatchedPatch::Output || patch.universe >= io->universesCount())
            continue;
        RequestedOutput request;
        request.universe = int(patch.universe);
        request.plugin = patch.plugin;
        request.name = patch.name;
        request.pluginMissing = patch.pluginMissing;
        request.index = patch.index;
        // (the patch knows the name of its line: no plugin is asked)
        Universe *universe = io->universe(patch.universe);
        const OutputPatch *fallback = universe != nullptr && patch.pluginMissing == false
                                      ? universe->fallbackOutputPatch(patch.index) : nullptr;
        if (fallback != nullptr && fallback->isPatched() && fallback->lineGone() == false)
        {
            // it came: the line of that name is the one it is on, open
            if (patch.name.isEmpty() == false && fallback->lineName() == patch.name && fallback->isOpen())
                continue;
            request.now = fallback->lineName();
        }
        list.append(request);
    }
    return list;
}

QList<SetupProblem> SetupProbes::controllers(const QList<SetupControllerState> &states, InputOutputMap *io)
{
    QList<SetupProblem> problems = controllers(states);
    if (io == nullptr)
        return problems;
    // the inputs the show asked for: the universe of each device
    QHash<QString, quint32> asked;
    for (const InputOutputMap::UnmatchedPatch &patch : io->unmatchedPatches())
    {
        if (patch.role == InputOutputMap::UnmatchedPatch::Input && patch.name.isEmpty() == false &&
            patch.universe < io->universesCount())
            asked.insert(patch.plugin + '|' + patch.name, patch.universe);
    }
    for (SetupProblem &problem : problems)
    {
        if (problem.kind != QLatin1String(ControllerMissing))
            continue;
        const auto it = asked.constFind(problem.target.device);
        if (it == asked.constEnd())
            continue;
        // (the line that took its number: another device's input or LEDs)
        QString other;
        InputPatch *input = io->inputPatch(*it);
        OutputPatch *leds = io->feedbackPatch(*it);
        if (input != nullptr && input->isPatched() && input->lineGone() == false && input->lineName().isEmpty() == false &&
            input->pluginName() + '|' + input->lineName() != problem.target.device)
            other = input->lineName();
        else if (leds != nullptr && leds->isPatched() && leds->lineGone() == false && leds->lineName().isEmpty() == false &&
                 leds->pluginName() + '|' + leds->lineName() != problem.target.device)
            other = leds->lineName();
        if (other.isEmpty())
            continue;
        problem.detail += ' ' + tr("Its universe was left with «%1»: disable it in Mappings (the LEDs would go to it too).")
                                .arg(other);
        problem.target.universes = { int(*it) };
    }

    // (w6fix) a controller there, enabled, whose LEDs the show sends to an
    // output this computer lacks: they fell back to the line of their number,
    // another device's (a synth, another controller). Only LEDs that fell back
    // (a request): a show of QLC+ may send them elsewhere on purpose. Item 4
    // («Los controladores MIDI se reconectan solos»): its deviceStates() takes
    // this over (the LEDs found by name, waiting instead of falling back)
    QHash<quint32, QString> ledsAsked;
    for (const InputOutputMap::UnmatchedPatch &patch : io->unmatchedPatches())
    {
        if (patch.role == InputOutputMap::UnmatchedPatch::Feedback && patch.pluginMissing == false &&
            patch.name.isEmpty() == false && patch.universe < io->universesCount())
            ledsAsked.insert(patch.universe, patch.name);
    }
    for (const SetupControllerState &state : states)
    {
        if (state.state != QLatin1String("ok") || state.mappings <= 0 || state.universe < 0 ||
            ledsAsked.contains(quint32(state.universe)) == false)
            continue;
        const QString asked = ledsAsked.value(quint32(state.universe));
        // (the patch knows the name of its line: no plugin is asked)
        const OutputPatch *leds = io->feedbackPatch(quint32(state.universe));
        if (leds == nullptr || leds->isPatched() == false || leds->lineGone() || leds->isOpen() == false ||
            leds->lineName().isEmpty() || leds->lineName() == asked)
            continue;
        SetupProblem problem = environmentProblem(ControllerLeds, controllerLedsKey(state.key), AreaControllers);
        problem.severity = SetupProblem::Warning;
        problem.count = state.mappings;
        problem.title = tr("The LEDs of %1 go out through «%2»").arg(state.name, leds->lineName());
        problem.detail = tr("The show sends them to «%1», which isn't on this computer: they would light another "
                            "device. Turn them off; the show keeps its own output for the computer that has it.")
                         .arg(asked);
        problem.publicText = QString("Controller LEDs on another output (%1)").arg(publicController(state));
        problem.target.page = QStringLiteral("mappings");
        problem.target.view = QStringLiteral("devices");
        problem.target.device = state.key;
        problem.target.universes = { state.universe };
        problem.actions.append(action(QStringLiteral("show"), tr("Go to Mappings")));
        problem.actions.append(action(QStringLiteral("ledsOff"), tr("Turn its LEDs off"), state.key));
        problems.append(problem);
    }
    return problems;
}

QList<SetupProblem> SetupProbes::notLoaded(Doc *doc)
{
    QList<SetupProblem> problems;
    if (doc == nullptr)
        return problems;
    QStringList names;
    const QList<Fixture *> fixtures = doc->fixtures();
    for (const Doc::LoadNote &note : doc->loadNotes())
    {
        if (note.kind != Doc::LoadNote::NotCreated)
            continue;
        // (patched again since: one of that name at that address)
        bool back = false;
        for (const Fixture *fxi : fixtures)
            back = back || (note.name.isEmpty() == false && fxi->name() == note.name &&
                            fxi->universe() == note.universe && fxi->address() == note.address);
        if (back == false)
            names.append(note.name.isEmpty() ? tr("(no name)") : note.name);
    }
    if (names.isEmpty())
        return problems;
    const int count = int(names.size());
    SetupProblem problem = contentProblem(FixturesNotLoaded, fixturesNotLoadedKey(), AreaFixtures, SetupProblem::Grave);
    problem.count = count;
    problem.title = tr("%n fixture(s) of the file not loaded", "", count);
    // (w6fix: by their number)
    problem.detail = tr("%1: their addresses are another fixture's, or their number is missing or repeated. "
                        "If you save, they are lost: patch them again, or fix the file before saving.", "", count)
                     .arg(namesText(names));
    problem.publicText = QString("%1 fixture(s) of the file not loaded").arg(count);
    problems.append(problem);
    return problems;
}

QList<SetupProblem> SetupProbes::standIns(Doc *doc)
{
    QList<SetupProblem> problems;
    if (doc == nullptr)
        return problems;
    struct Type
    {
        QString manufacturer, model, mode;
        QList<quint32> ids;
        QStringList names;
        bool darkOnly = false;
    };
    QList<Type> types;
    QHash<QString, int> index;
    for (const Fixture *fxi : sortedFixtures(doc))
    {
        if (fxi->isStandIn() == false)
            continue;
        const QString key = fixturesStandInKey(fxi->standInManufacturer(), fxi->standInModel(), fxi->standInMode());
        int i = index.value(key, -1);
        if (i < 0)
        {
            i = int(types.size());
            index.insert(key, i);
            types.append(Type { fxi->standInManufacturer(), fxi->standInModel(), fxi->standInMode(), {}, {}, false });
        }
        types[i].ids.append(fxi->id());
        types[i].names.append(fxi->name());
        types[i].darkOnly = types[i].darkOnly || fxi->isDarkOnly();
    }
    for (const Type &type : std::as_const(types))
    {
        const int count = int(type.ids.size());
        SetupProblem problem = environmentProblem(FixturesStandIn,
                                                  fixturesStandInKey(type.manufacturer, type.model, type.mode),
                                                  AreaFixtures);
        // (several channels: it can only go dark; one: a dimmer, as before)
        problem.severity = type.darkOnly ? SetupProblem::Grave : SetupProblem::Warning;
        problem.count = count;
        problem.title = tr("%n fixture(s) of «%1 %2» without their definition", "", count).arg(type.manufacturer, type.model);
        problem.detail = (type.darkOnly
                ? tr("%1. That definition (or its mode «%2») isn't on this computer: they only go dark "
                     "(Blackout, the masters, Stop all); nothing lights them.")
                : tr("%1. That definition (or its mode «%2») isn't on this computer: they work as plain dimmers."))
                .arg(namesText(type.names), type.mode);
        problem.publicText = QString("%1 fixture(s) without their definition").arg(count);
        problem.target.page = QStringLiteral("patch");
        problem.target.view = QStringLiteral("list");
        problem.target.ids = type.ids;
        problem.target.manufacturer = type.manufacturer;
        problem.target.model = type.model;
        problem.actions.append(action(QStringLiteral("show"), tr("See in Patch")));
        problem.actions.append(action(QStringLiteral("showFixtures"), tr("Fixtures of this show…")));
        problem.actions.append(action(QStringLiteral("searchGdtf"), tr("Search GDTF-Share…"),
                                      QVariantMap({ { "manufacturer", type.manufacturer }, { "model", type.model } })));
        problems.append(problem);
    }
    return problems;
}

QList<SetupProblem> SetupProbes::files(const QStringList &missing, const QDateTime &checkedAt)
{
    QList<SetupProblem> problems;
    if (missing.isEmpty())
        return problems;
    QStringList names;
    for (const QString &path : missing)
        names.append(QFileInfo(path).fileName());
    const int count = int(missing.size());
    SetupProblem problem = environmentProblem(FilesMissing, key(FilesMissing), AreaFiles);
    problem.severity = SetupProblem::Warning;
    problem.count = count;
    problem.title = tr("%n file(s) of the show missing", "", count);
    // (w6fix: by their number: one file, «sin él»)
    problem.detail = tr("%1. The show plays without them.", "", count).arg(namesText(names));
    if (checkedAt.isValid())
        problem.detail += ' ' + tr("Looked for at %1.").arg(QLocale().toString(checkedAt.time(), QLocale::ShortFormat));
    problem.publicText = QString("%1 file(s) of the show missing").arg(count);
    problem.target.page = QStringLiteral("files");
    problem.actions.append(action(QStringLiteral("show"), tr("Look in a folder…")));
    problems.append(problem);
    return problems;
}

QList<SetupProblem> SetupProbes::plan(PatchManager *patch, Doc *doc, qreal sameSpotMm)
{
    QList<SetupProblem> problems;
    if (patch == nullptr || doc == nullptr)
        return problems;

    const QList<quint32> outside = patch->fixturesOutsideStage();
    if (outside.isEmpty() == false)
    {
        const int count = int(outside.size());
        SetupProblem problem = contentProblem(PlanOutside, key(PlanOutside, idsKey(outside)), AreaPlan, SetupProblem::Warning);
        problem.count = count;
        problem.title = tr("%n fixture(s) outside the stage", "", count);
        // (w6fix: by their number: one fixture, «llévalo»)
        problem.detail = tr("%1. Make the stage bigger, or move them onto it.", "", count)
                         .arg(namesText(fixtureNames(doc, outside)));
        problem.publicText = QString("%1 fixture(s) outside the stage").arg(count);
        problem.target.page = QStringLiteral("patch");
        problem.target.view = QStringLiteral("plan");
        problem.target.ids = outside;
        problem.actions.append(action(QStringLiteral("show"), tr("See on the plan")));
        problem.actions.append(action(QStringLiteral("growStage"), tr("Make the stage bigger")));
        problems.append(problem);
    }

    for (const QList<quint32> &group : patch->fixturesOnSameSpot(sameSpotMm))
    {
        const int count = int(group.size());
        SetupProblem problem = contentProblem(PlanSameSpot, key(PlanSameSpot, idsKey(group)), AreaPlan, SetupProblem::Warning);
        problem.count = count;
        problem.title = tr("%n fixture(s) on the same spot of the plan", "", count);
        // (w6fix: once marked as fine, without the advice to mark it)
        problem.fineDetail = tr("%1: less than %2 cm apart.")
                             .arg(namesText(fixtureNames(doc, group))).arg(qRound(sameSpotMm / 10.0));
        problem.detail = problem.fineDetail + ' ' + tr("If they hang together, mark it as fine.");
        problem.publicText = QString("%1 fixture(s) on the same spot of the plan").arg(count);
        problem.target.page = QStringLiteral("patch");
        problem.target.view = QStringLiteral("plan");
        problem.target.ids = group;
        problem.actions.append(action(QStringLiteral("show"), tr("See on the plan")));
        problems.append(problem);
    }
    return problems;
}

QList<SetupProblem> SetupProbes::autoPlaced(const QList<quint32> &ids, Doc *doc)
{
    QList<SetupProblem> problems;
    if (doc == nullptr)
        return problems;
    QList<quint32> placed;
    for (quint32 id : ids)
    {
        if (doc->fixture(id) != nullptr)
            placed.append(id);
    }
    if (placed.isEmpty())
        return problems;
    std::sort(placed.begin(), placed.end());
    const int count = int(placed.size());
    SetupProblem problem = contentProblem(PlanAutoPlaced, key(PlanAutoPlaced), AreaPlan, SetupProblem::Info);
    problem.count = count;
    problem.title = tr("%n fixture(s) placed on the plan by themselves at the opening", "", count);
    // (w6fix: by their number)
    problem.detail = tr("The file didn't say where they are: %1. Move them to their place and save.", "", count)
                     .arg(namesText(fixtureNames(doc, placed)));
    problem.publicText = QString("%1 fixture(s) placed on the plan at the opening").arg(count);
    problem.target.page = QStringLiteral("patch");
    problem.target.view = QStringLiteral("plan");
    problem.target.ids = placed;
    problem.actions.append(action(QStringLiteral("show"), tr("See on the plan")));
    problems.append(problem);
    return problems;
}

QList<SetupProblem> SetupProbes::follow(PatchManager *patch, Doc *doc)
{
    QList<SetupProblem> problems;
    if (patch == nullptr || doc == nullptr)
        return problems;
    struct Type
    {
        QString manufacturer, model, mode;
        QList<quint32> ids;
        bool travel = false;
        bool height = false;
    };
    QList<Type> types;
    QHash<QString, int> index;
    for (const Fixture *fxi : sortedFixtures(doc))
    {
        if (fxi->isStandIn())
            continue;
        bool aimable = false;
        for (quint32 c = 0; c < fxi->channels() && aimable == false; c++)
            aimable = Programmer::isPositionChannel(fxi->channel(c));
        if (aimable == false)
            continue;
        bool guessed = false;
        const AimMount mount = patch->aimMount(fxi->id(), &guessed);
        // (a scanner: Follow leaves it)
        if (mount.mirror)
            continue;
        const bool noHeight = patch->aimHeightGuessed(fxi->id());
        if (guessed == false && noHeight == false)
            continue;
        const QString key = fxi->typeKey();
        int i = index.value(key, -1);
        if (i < 0)
        {
            i = int(types.size());
            index.insert(key, i);
            types.append(Type { fxi->typeManufacturer(), fxi->typeModel(), fxi->typeMode(), {}, false, false });
        }
        types[i].ids.append(fxi->id());
        types[i].travel = types[i].travel || guessed;
        types[i].height = types[i].height || noHeight;
    }
    for (const Type &type : std::as_const(types))
    {
        const int count = int(type.ids.size());
        SetupProblem problem = contentProblem(FollowGuessed, key(FollowGuessed, type.manufacturer + '/' + type.model + '/' + type.mode),
                                              AreaFollow, SetupProblem::Info);
        problem.count = count;
        const QString what = type.travel && type.height ? tr("Follow doesn't know their pan/tilt travel nor their height")
                           : type.travel ? tr("Follow doesn't know their pan/tilt travel")
                                         : tr("Follow doesn't know their height");
        problem.title = QStringLiteral("%1 (%2): %3").arg(type.model).arg(count).arg(what);
        QStringList detail;
        if (type.travel)
            detail.append(tr("It supposes %1° × %2°, the usual one of a moving head.").arg(540).arg(270));
        // (Parte 2 · 5, w5b: by their number: one fixture, «cuelga», «ponlo»)
        if (type.height)
            detail.append(tr("It supposes they hang at %1 m.", "", count).arg(PatchManager::defaultHeight() / 1000));
        detail.append(tr("Set them in «Height and facing» for Follow to aim right.", "", count));
        problem.detail = detail.join(' ');
        problem.publicText = QString("%1 moving head(s) without their travel or height for Follow").arg(count);
        problem.target.page = QStringLiteral("aim");
        problem.target.ids = type.ids;
        problem.target.manufacturer = type.manufacturer;
        problem.target.model = type.model;
        problem.actions.append(action(QStringLiteral("show"), tr("Height and facing…")));
        problems.append(problem);
    }
    return problems;
}

QString SetupProbes::strictFunction(const QString &channelName)
{
    // the words that say nothing of the function
    static const QSet<QString> fillers({ "fine", "coarse", "led", "leds", "ch", "chan", "channel", "main", "master",
                                         "colour", "color", "mix", "mixing", "level", "value", "msb", "lsb", "aura",
                                         "16bit", "8bit" });
    static const QHash<QString, QString> functions({
        { "red", "red" }, { "green", "green" }, { "blue", "blue" }, { "white", "white" }, { "ww", "white" },
        { "cw", "white" }, { "amber", "amber" }, { "uv", "uv" }, { "cyan", "cyan" }, { "magenta", "magenta" },
        { "yellow", "yellow" }, { "lime", "lime" }, { "pan", "pan" }, { "tilt", "tilt" }, { "zoom", "zoom" },
        { "focus", "focus" }, { "iris", "iris" }, { "dimmer", "dimmer" }, { "intensity", "dimmer" },
        { "cto", "temperature" }, { "ctc", "temperature" }, { "ctb", "temperature" }, { "cct", "temperature" },
        { "temperature", "temperature" }, { "temp", "temperature" } });
    QString text;
    for (const QChar c : channelName.toLower())
        text += c.isLetterOrNumber() ? c : QChar(' ');
    QStringList words;
    for (const QString &word : text.split(' ', Qt::SkipEmptyParts))
    {
        bool number = false;
        word.toInt(&number);
        if (number || fillers.contains(word))
            continue;
        words.append(word);
    }
    // (only the function word: «Red Laser», «Warm White» are left out)
    return words.size() == 1 ? functions.value(words.first()) : QString();
}

namespace
{

/** The function an attribute of Programmer is of ("" none of the strict ones) */
QString attributeFunction(const QString &attribute)
{
    static const QHash<QString, QString> functions({
        { "red", "red" }, { "green", "green" }, { "blue", "blue" }, { "white", "white" }, { "amber", "amber" },
        { "uv", "uv" }, { "cyan", "cyan" }, { "magenta", "magenta" }, { "yellow", "yellow" }, { "lime", "lime" },
        { "pan", "pan" }, { "tilt", "tilt" }, { "zoom", "zoom" }, { "focus", "focus" }, { "iris", "iris" },
        { "dimmer", "dimmer" }, { "cto", "temperature" }, { "ctc", "temperature" }, { "ctb", "temperature" } });
    return functions.value(attribute);
}

/** How the check names an attribute of Programmer */
QString attributeText(const QString &attribute)
{
    static const QHash<QString, const char *> texts({
        { "red", QT_TRANSLATE_NOOP("SetupProbes", "red") }, { "green", QT_TRANSLATE_NOOP("SetupProbes", "green") },
        { "blue", QT_TRANSLATE_NOOP("SetupProbes", "blue") },
        { "white", QT_TRANSLATE_NOOP("SetupProbes", "white (colour mix)") },
        { "amber", QT_TRANSLATE_NOOP("SetupProbes", "amber") }, { "uv", QT_TRANSLATE_NOOP("SetupProbes", "UV") },
        { "cyan", QT_TRANSLATE_NOOP("SetupProbes", "cyan") }, { "magenta", QT_TRANSLATE_NOOP("SetupProbes", "magenta") },
        { "yellow", QT_TRANSLATE_NOOP("SetupProbes", "yellow") }, { "lime", QT_TRANSLATE_NOOP("SetupProbes", "lime") },
        { "pan", QT_TRANSLATE_NOOP("SetupProbes", "pan") }, { "tilt", QT_TRANSLATE_NOOP("SetupProbes", "tilt") },
        { "zoom", QT_TRANSLATE_NOOP("SetupProbes", "zoom") }, { "focus", QT_TRANSLATE_NOOP("SetupProbes", "focus") },
        { "iris", QT_TRANSLATE_NOOP("SetupProbes", "iris") }, { "dimmer", QT_TRANSLATE_NOOP("SetupProbes", "dimmer") },
        { "cto", QT_TRANSLATE_NOOP("SetupProbes", "colour temperature") },
        { "ctc", QT_TRANSLATE_NOOP("SetupProbes", "colour temperature") },
        { "ctb", QT_TRANSLATE_NOOP("SetupProbes", "colour temperature") },
        { "colorwheel", QT_TRANSLATE_NOOP("SetupProbes", "colour wheel") },
        { "colormacro", QT_TRANSLATE_NOOP("SetupProbes", "colour macro") },
        { "gobo", QT_TRANSLATE_NOOP("SetupProbes", "gobo") }, { "shutter", QT_TRANSLATE_NOOP("SetupProbes", "shutter") },
        { "prism", QT_TRANSLATE_NOOP("SetupProbes", "prism") }, { "frost", QT_TRANSLATE_NOOP("SetupProbes", "frost") } });
    const char *text = texts.value(attribute, nullptr);
    return text != nullptr ? SetupProbes::tr(text) : attribute;
}

} // namespace

QList<SetupProblem> SetupProbes::misread(Doc *doc)
{
    QList<SetupProblem> problems;
    if (doc == nullptr)
        return problems;
    struct Type
    {
        const QLCFixtureMode *mode = nullptr;
        QString manufacturer, model, modeName;
        QList<quint32> ids;
        QStringList channels;
    };
    QList<Type> types;
    QHash<const QLCFixtureMode *, int> index;
    for (const Fixture *fxi : sortedFixtures(doc))
    {
        const QLCFixtureMode *mode = fxi->fixtureMode();
        if (mode == nullptr || fxi->isStandIn() || isGenericDimmer(fxi))
            continue;
        int i = index.value(mode, -2);
        if (i == -2)
        {
            // (each type once a run: its channels read by the strict rule)
            QStringList flagged;
            for (const QLCChannel *ch : mode->channels())
            {
                const QString function = strictFunction(ch->name());
                if (function.isEmpty())
                    continue;
                const QString attribute = FXScene::attributeOf(ch);
                // (one that falls back to its own name is normal: effects, macros)
                if (attribute.isEmpty() || attribute == ch->name().trimmed().toLower())
                    continue;
                const QString read = attributeFunction(attribute);
                if (read == function)
                    continue;
                const QString line = tr("«%1» is programmed as %2").arg(ch->name(), attributeText(attribute));
                if (flagged.contains(line) == false)
                    flagged.append(line);
            }
            i = flagged.isEmpty() ? -1 : int(types.size());
            index.insert(mode, i);
            if (i >= 0)
            {
                const QLCFixtureDef *def = fxi->fixtureDef();
                types.append(Type { mode, def != nullptr ? def->manufacturer() : QString(),
                                    def != nullptr ? def->model() : QString(), mode->name(), {}, flagged });
            }
        }
        if (i >= 0)
            types[i].ids.append(fxi->id());
    }
    for (const Type &type : std::as_const(types))
    {
        const int count = int(type.ids.size());
        SetupProblem problem = contentProblem(ChannelsMisread,
                                              key(ChannelsMisread, type.manufacturer + '/' + type.model + '/' + type.modeName),
                                              AreaChannels, SetupProblem::Info);
        problem.count = count;
        problem.title = QStringLiteral("%1 (%2): %3").arg(type.model).arg(count).arg(type.channels.join(QStringLiteral("; ")));
        problem.detail = tr("Palettes, FX and the Quick panel treat them as that; recorded scenes play the same. "
                            "The definition can say what they are.");
        problem.publicText = QString("%1 channel(s) of a fixture type read as something else").arg(type.channels.size());
        problem.target.page = QStringLiteral("fixtures");
        problem.target.ids = type.ids;
        problem.target.manufacturer = type.manufacturer;
        problem.target.model = type.model;
        problem.actions.append(action(QStringLiteral("show"), tr("See the definition")));
        problems.append(problem);
    }
    return problems;
}

QList<SetupProblem> SetupProbes::names(Doc *doc, ZoneManager *zones)
{
    QList<SetupProblem> problems;
    if (doc == nullptr)
        return problems;
    auto repeated = [&problems](const QString &kind, const QString &subject, const QString &title, int count,
                                const SetupTarget &target, const QString &publicText) {
        SetupProblem problem = contentProblem(kind, key(kind, subject), AreaNames, SetupProblem::Info);
        problem.count = count;
        problem.title = title;
        problem.detail = tr("Importing from another show or mapping by name may take one for the other.");
        problem.publicText = publicText;
        problem.target = target;
        problem.actions.append(action(QStringLiteral("show"), tr("See them")));
        problems.append(problem);
    };

    // fixtures
    QMap<QString, QList<quint32>> fixtures;
    QHash<QString, QString> shown;
    for (const Fixture *fxi : sortedFixtures(doc))
    {
        const QString folded = foldedName(fxi->name());
        if (folded.isEmpty())
            continue;
        fixtures[folded].append(fxi->id());
        if (shown.contains(folded) == false)
            shown.insert(folded, fxi->name().simplified());
    }
    for (auto it = fixtures.constBegin(); it != fixtures.constEnd(); ++it)
    {
        if (it->size() < 2)
            continue;
        SetupTarget target;
        target.page = QStringLiteral("patch");
        target.view = QStringLiteral("list");
        target.ids = it.value();
        repeated(NamesFixtures, it.key(), tr("There are %n fixtures «%1»", "", int(it->size())).arg(shown.value(it.key())),
                 int(it->size()), target, QString("%1 fixtures with the same name").arg(it->size()));
    }

    // fixture groups (w6fix: not those the colour effects make for themselves,
    // «CHASE (FX)»: Patch doesn't show them, nothing pairs them by name)
    QMap<QString, QList<quint32>> groups;
    shown.clear();
    for (const FixtureGroup *group : doc->fixtureGroups())
    {
        if (PatchManager::isEffectGroup(group))
            continue;
        const QString folded = foldedName(group->name());
        if (folded.isEmpty())
            continue;
        groups[folded].append(group->id());
        if (shown.contains(folded) == false)
            shown.insert(folded, group->name().simplified());
    }
    for (auto it = groups.constBegin(); it != groups.constEnd(); ++it)
    {
        if (it->size() < 2)
            continue;
        SetupTarget target;
        target.page = QStringLiteral("patch");
        target.view = QStringLiteral("groups");
        // (the ids of the fixture groups)
        QList<quint32> ids = it.value();
        std::sort(ids.begin(), ids.end());
        target.ids = ids;
        repeated(NamesGroups, it.key(), tr("There are %n fixture groups «%1»", "", int(it->size())).arg(shown.value(it.key())),
                 int(it->size()), target, QString("%1 fixture groups with the same name").arg(it->size()));
    }

    // the scenes of each group of Live, by type (one in two groups is in
    // each); the others among themselves
    struct Scenes
    {
        QString group;
        QList<quint32> ids;
        QString name;
    };
    QMap<QString, Scenes> scenes;
    QSet<quint32> grouped;
    auto addScene = [&scenes, doc](const QString &groupKey, const QString &groupName, quint32 id) {
        const Function *f = doc->function(id);
        if (f == nullptr || f->isVisible() == false)
            return;
        const QString folded = foldedName(f->name());
        if (folded.isEmpty())
            return;
        const QString subject = groupKey + '/' + Function::typeToString(f->type()) + '/' + folded;
        Scenes &s = scenes[subject];
        s.group = groupName;
        if (s.ids.contains(id) == false)
            s.ids.append(id);
        if (s.name.isEmpty())
            s.name = f->name().simplified();
    };
    QMap<QString, QList<quint32>> liveGroups;
    shown.clear();
    if (zones != nullptr)
    {
        for (int i = 0; i < zones->count(); i++)
        {
            const Zone *zone = zones->zone(i);
            if (zone == nullptr)
                continue;
            for (quint32 id : zone->functionIDs())
            {
                addScene(QString::number(zone->id()), zone->name(), id);
                grouped.insert(id);
            }
            const QString folded = foldedName(zone->name());
            if (folded.isEmpty() == false)
            {
                liveGroups[folded].append(zone->id());
                if (shown.contains(folded) == false)
                    shown.insert(folded, zone->name().simplified());
            }
        }
    }
    for (const Function *f : doc->functions())
    {
        if (grouped.contains(f->id()) == false)
            addScene(QStringLiteral("-"), QString(), f->id());
    }
    for (auto it = scenes.constBegin(); it != scenes.constEnd(); ++it)
    {
        if (it->ids.size() < 2)
            continue;
        QList<quint32> ids = it->ids;
        std::sort(ids.begin(), ids.end());
        SetupTarget target;
        target.page = QStringLiteral("scenes");
        target.ids = ids;
        target.functionId = int(ids.first());
        const int count = int(ids.size());
        repeated(NamesScenes, it.key(),
                 it->group.isEmpty() ? tr("There are %n scenes «%1» outside the groups", "", count).arg(it->name)
                                     : tr("There are %n scenes «%1» in «%2»", "", count).arg(it->name, it->group),
                 count, target, QString("%1 scenes of one group with the same name").arg(count));
    }
    for (auto it = liveGroups.constBegin(); it != liveGroups.constEnd(); ++it)
    {
        if (it->size() < 2)
            continue;
        SetupTarget target;
        target.page = QStringLiteral("live");
        repeated(NamesLiveGroups, it.key(), tr("There are %n groups «%1» in Live", "", int(it->size())).arg(shown.value(it.key())),
                 int(it->size()), target, QString("%1 groups of Live with the same name").arg(it->size()));
    }
    return problems;
}

QList<SetupProblem> SetupProbes::mappings(ControlMapper *mapper)
{
    QList<SetupProblem> problems;
    if (mapper == nullptr)
        return problems;
    QList<quint32> ids;
    for (int id : mapper->deadMappings())
        ids.append(quint32(id));
    if (ids.isEmpty())
        return problems;
    const int count = int(ids.size());
    SetupProblem problem = contentProblem(MappingsDead, key(MappingsDead, idsKey(ids)), AreaMappings, SetupProblem::Info);
    problem.count = count;
    problem.title = tr("%n mapping(s) drive nothing any more", "", count);
    problem.detail = tr("What they moved was deleted. Give them another target, or delete them.");
    problem.publicText = QString("%1 mapping(s) drive nothing").arg(count);
    problem.target.page = QStringLiteral("mappings");
    problem.target.view = QStringLiteral("mappings");
    problem.target.mappingId = int(ids.first());
    problem.actions.append(action(QStringLiteral("show"), tr("Go to Mappings")));
    problems.append(problem);
    return problems;
}

QList<SetupProblem> SetupProbes::gdtf(const QVariantList &updates, const QDateTime &listDate, Doc *doc)
{
    QList<SetupProblem> problems;
    if (doc == nullptr || updates.isEmpty())
        return problems;
    // the types patched in the show (their definitions of this library)
    QSet<QString> patched;
    for (const Fixture *fxi : doc->fixtures())
    {
        const QLCFixtureDef *def = fxi->fixtureDef();
        if (def != nullptr && fxi->isStandIn() == false)
            patched.insert(def->manufacturer() + '/' + def->model());
    }
    QStringList subjects, models;
    for (const QVariant &v : updates)
    {
        const QVariantMap update = v.toMap();
        const QString type = update.value("manufacturer").toString() + '/' + update.value("model").toString();
        if (patched.contains(type) == false)
            continue;
        subjects.append(type + ':' + update.value("rid").toString());
        models.append(update.value("model").toString());
    }
    if (subjects.isEmpty())
        return problems;
    std::sort(subjects.begin(), subjects.end());
    const int count = int(subjects.size());
    SetupProblem problem = contentProblem(GdtfNewer, key(GdtfNewer, subjects.join(',')), AreaGdtf, SetupProblem::Info);
    problem.count = count;
    problem.title = tr("%n fixture type(s) of the show have a newer revision on GDTF-Share", "", count);
    problem.detail = listDate.isValid()
            ? tr("By the list of %1: %2.").arg(QLocale().toString(listDate.date(), QLocale::ShortFormat), namesText(models))
            : tr("By the saved list: %1.").arg(namesText(models));
    problem.publicText = QString("%1 fixture type(s) with a newer revision on GDTF-Share").arg(count);
    problem.target.page = QStringLiteral("gdtf");
    problem.actions.append(action(QStringLiteral("show"), tr("See on GDTF-Share…")));
    // (w5b: it names GDTF-Share, never taken for «Revisar de nuevo»)
    problem.actions.append(action(QStringLiteral("checkGdtf"), tr("Ask GDTF-Share now")));
    problems.append(problem);
    return problems;
}

QList<SetupProblem> SetupProbes::importStandIns(PatchManager *patch, Doc *doc)
{
    QList<SetupProblem> problems;
    if (patch == nullptr || doc == nullptr)
        return problems;
    struct Type
    {
        QString name;
        QList<quint32> ids;
        int channels = 0;
    };
    QMap<QString, Type> types;
    for (const Fixture *fxi : sortedFixtures(doc))
    {
        const QString type = patch->importType(fxi->id());
        // (still a generic dimmer, of more than one channel: one of one is
        // the right thing for a CO2 jet or a blinder)
        if (type.isEmpty() || isGenericDimmer(fxi) == false || fxi->isStandIn() || fxi->channels() <= 1)
            continue;
        Type &t = types[foldedName(type)];
        t.name = type;
        t.ids.append(fxi->id());
        t.channels = qMax(t.channels, int(fxi->channels()));
    }
    for (auto it = types.constBegin(); it != types.constEnd(); ++it)
    {
        const int count = int(it->ids.size());
        SetupProblem problem = contentProblem(FixturesStandInImport, key(FixturesStandInImport, it.key()), AreaFixtures,
                                              SetupProblem::Warning);
        problem.count = count;
        problem.title = tr("%1 (%n in the table): generic dimmers of %2 channels", "", count).arg(it->name).arg(it->channels);
        problem.detail = tr("The library had no such fixture when the table was imported: Program treats all "
                            "their channels as dimmers. Import the table again and choose the fixture.");
        problem.publicText = QString("%1 generic dimmer(s) of a table import").arg(count);
        problem.target.page = QStringLiteral("patch");
        problem.target.view = QStringLiteral("list");
        problem.target.ids = it->ids;
        problem.actions.append(action(QStringLiteral("show"), tr("See in Patch")));
        problem.actions.append(action(QStringLiteral("importTable"), tr("Import again…")));
        problems.append(problem);
    }
    return problems;
}

/*********************************************************************
 * The environment
 *********************************************************************/

QList<SetupProblem> SetupProbes::environmentProblems(DtcCore *core, const NetworkWatcher::Snapshot &snapshot,
                                                     const QVariantList *presentDevices)
{
    QList<SetupProblem> problems;
    // (a show loading: its patches aren't all made yet)
    if (core == nullptr || core->doc() == nullptr || core->doc()->isClearingOrLoading())
        return problems;
    Doc *doc = core->doc();
    const QHash<QString, int> mappings = mappingsPerDevice(core->mapping());
    const NetworkWatcher *watcher = core->io() != nullptr ? core->io()->network() : nullptr;
    // (Parte 2 · 6: with what the show asked for and didn't get)
    problems += outputs(doc, requestedOutputs(doc->inputOutputMap()), snapshot, watcher);
    problems += network(doc, snapshot, mappings, watcher);
    problems += controllers(controllerStates(core->mapping(), doc->inputOutputMap(), presentDevices),
                            doc->inputOutputMap());
    sort(problems);
    return problems;
}

QList<SetupProblem> SetupProbes::environmentProblems(DtcCore *core)
{
    NetworkWatcher *watcher = core != nullptr && core->io() != nullptr ? core->io()->network() : nullptr;
    const NetworkWatcher::Snapshot snapshot = watcher != nullptr && watcher->hasSnapshot()
                                              ? watcher->snapshot() : NetworkWatcher::Snapshot();
    return environmentProblems(core, snapshot);
}

void SetupProbes::sort(QList<SetupProblem> &problems)
{
    auto areaRank = [](const QString &area) {
        static const QStringList order({ AreaOutputs, AreaNetwork, AreaControllers, AreaFixtures, AreaFiles, AreaPlan,
                                         AreaFollow, AreaChannels, AreaNames, AreaMappings, AreaGdtf });
        const int rank = int(order.indexOf(area));
        return rank < 0 ? int(order.size()) : rank;
    };
    auto firstUniverse = [](const SetupProblem &p) {
        return p.target.universes.isEmpty() ? INT_MAX
                                            : *std::min_element(p.target.universes.begin(), p.target.universes.end());
    };
    std::stable_sort(problems.begin(), problems.end(), [&](const SetupProblem &a, const SetupProblem &b) {
        if (a.severity != b.severity)
            return a.severity < b.severity;
        const int ra = areaRank(a.area), rb = areaRank(b.area);
        if (ra != rb)
            return ra < rb;
        if (a.area != b.area)
            return a.area < b.area;
        const int ua = firstUniverse(a), ub = firstUniverse(b);
        if (ua != ub)
            return ua < ub;
        return a.key < b.key;
    });
}

QVariantList SetupProbes::toVariantList(const QList<SetupProblem> &problems)
{
    QVariantList list;
    for (const SetupProblem &problem : problems)
        list.append(problem.toMap());
    return list;
}

/*********************************************************************
 * «Ocultar por ahora»
 *********************************************************************/

HiddenProblems::HiddenProblems(QObject *parent)
    : QObject(parent)
    , m_hasEnvironment(false)
{
}

void HiddenProblems::hide(const QString &key)
{
    if (key.isEmpty() || m_keys.contains(key))
        return;
    m_keys.insert(key);
    emit changed();
}

void HiddenProblems::unhide(const QString &key)
{
    if (m_keys.remove(key))
        emit changed();
}

bool HiddenProblems::isHidden(const QString &key) const
{
    return m_keys.contains(key);
}

QStringList HiddenProblems::keys() const
{
    QStringList list(m_keys.constBegin(), m_keys.constEnd());
    std::sort(list.begin(), list.end());
    return list;
}

bool HiddenProblems::isEmpty() const
{
    return m_keys.isEmpty();
}

void HiddenProblems::clear()
{
    if (m_keys.isEmpty())
        return;
    m_keys.clear();
    emit changed();
}

void HiddenProblems::setEnvironment(const QString &signature)
{
    const bool changedPlace = m_hasEnvironment && signature != m_environment;
    m_environment = signature;
    m_hasEnvironment = true;
    // (another network, an interface or a controller plugged in or out:
    // what was hidden here may not be what is wrong now)
    if (changedPlace)
        clear();
}

QString HiddenProblems::environmentSignature(const NetworkWatcher::Snapshot &snapshot, const QStringList &lines)
{
    QStringList addresses;
    for (const NetworkWatcher::Address &a : snapshot)
        addresses.append(a.ip);
    std::sort(addresses.begin(), addresses.end());
    addresses.erase(std::unique(addresses.begin(), addresses.end()), addresses.end());
    QStringList sortedLines = lines;
    std::sort(sortedLines.begin(), sortedLines.end());
    return addresses.join(',') + '\n' + sortedLines.join('\n');
}

QList<SetupProblem> HiddenProblems::visible(const QList<SetupProblem> &problems) const
{
    QList<SetupProblem> list;
    for (const SetupProblem &problem : problems)
    {
        if (m_keys.contains(problem.key) == false)
            list.append(problem);
    }
    return list;
}
