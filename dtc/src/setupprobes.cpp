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
#include <QPointer>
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
const char *const SetupProbes::FixturesStandIn = "fixtures.standIn";
const char *const SetupProbes::FixturesNotLoaded = "fixtures.notLoaded";

const char *const SetupProbes::AreaOutputs = "outputs";
const char *const SetupProbes::AreaNetwork = "network";
const char *const SetupProbes::AreaControllers = "controllers";
const char *const SetupProbes::AreaFixtures = "fixtures";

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
    for (const RequestedOutput &r : requested)
    {
        if (r.universe < 0 || quint32(r.universe) >= count || r.plugin.isEmpty())
            continue;
        OutputGroup output;
        output.kind = OutputMissing;
        output.plugin = r.plugin;
        output.name = r.name;
        output.pluginMissing = r.pluginMissing;
        add(output, r.universe);
        asked.insert(r.universe);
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
            if (output.byNumber)
                problem.detail = tr("Its output is line %1 of %2, which this computer doesn't have.")
                                 .arg(output.line + 1).arg(output.plugin);
            else if (output.pluginMissing)
                problem.detail = tr("The show sends it through %1, which is not installed.").arg(output.plugin);
            else
                problem.detail = tr("The show sends it through %1 — %2, which is not on this computer.")
                                 .arg(output.plugin, output.name);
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
    // Item 4 («Los controladores MIDI se reconectan solos»): replace this
    // with ControlMapper::deviceStates(), which knows the devices that went
    // and the ones being opened again
    QList<SetupControllerState> states;
    if (io == nullptr)
        return states;
    const QHash<QString, int> mappings = mappingsPerDevice(mapper);

    // the devices enabled: their input patch (and their LEDs)
    QSet<QString> enabled;
    for (quint32 u = 0; u < io->universesCount(); u++)
    {
        InputPatch *input = io->inputPatch(u);
        if (input == nullptr || input->plugin() == nullptr || input->isPatched() == false ||
            input->lineName().isEmpty())
            continue;
        SetupControllerState state;
        state.name = input->lineName();
        state.key = input->pluginName() + '|' + state.name;
        // (a device in two universes, a QLC+ show: the first one)
        if (enabled.contains(state.key))
            continue;
        enabled.insert(state.key);
        state.kind = kindOfPlugin(input->pluginName());
        state.universe = int(u);
        state.mappings = mappings.value(state.key);
        OutputPatch *leds = io->feedbackPatch(u);
        if (input->lineGone())
        {
            state.state = QStringLiteral("gone");
        }
        else if (input->isOpen() == false)
        {
            state.state = QStringLiteral("failed");
            state.reason = QStringLiteral("input");
        }
        else if (leds != nullptr && leds->isPatched() && leds->lineGone() == false && leds->isOpen() == false)
        {
            state.state = QStringLiteral("failed");
            state.reason = QStringLiteral("leds");
        }
        else
        {
            state.state = QStringLiteral("ok");
        }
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
        else if (state.state == QLatin1String("failed"))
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
    problems += outputs(doc, {}, snapshot, watcher);
    problems += network(doc, snapshot, mappings, watcher);
    problems += controllers(controllerStates(core->mapping(), doc->inputOutputMap(), presentDevices));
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
        static const QStringList order({ AreaOutputs, AreaNetwork, AreaControllers, AreaFixtures });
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
