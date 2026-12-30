/*
  DMX Total Control
  controlmapper.cpp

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
#include <QTime>
#include <QTimer>
#include <QDebug>
#include <QGuiApplication>
#include <QKeySequence>
#include <QKeyEvent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QLocale>
#include <QHostAddress>
#include <QSet>
#include <QDateTime>
#include <QRegularExpression>
#include <QSaveFile>
#include <QFileInfo>
#include <qmath.h>
#include <algorithm>
#include <functional>

#include "controlmapper.h"
#include "ledcolours.h"
#include "padlights.h"
#include "playbackmanager.h"
#include "cuelisteditor.h"
#include "iomanager.h"
// (Parte 2 · 4: the MIDI ports looked at again, the session log)
#include "midiwatcher.h"
#include "sessionlog.h"
#include "appsettings.h"
#include "drivecontrol.h"
#include "zonemanager.h"
#include "livemixer.h"
#include "showsurface.h"
#include "showparts.h"
#include "qlcexchange.h"
#include "palettemanager.h"
#include "dtccore.h"
#include "liverecall.h"
#include "zone.h"
#include "scenetaps.h"

#include "inputoutputmap.h"
#include "ioplugincache.h"
// (Parte 2 · 6, w6fix: the patches a show asked for, kept)
#include "universe.h"
#include "functionparent.h"
#include "qlcioplugin.h"
#include "outputpatch.h"
#include "inputpatch.h"
#include "mastertimer.h"
#include "function.h"
#include "cuelist.h"
#include "scene.h"
#include "fixturegroup.h"
#include "doc.h"

#define KXMLDTCMapping QStringLiteral("Mapping")

// the MIDI channel in the 4 top bits of an input channel (OMNI mode)
#define MIDI_OMNI 16
// a parameter of the feedback patch of a MIDI device: it gets the tempo
#define KParameterClock "dtcClockOut"
#define MONITOR_SIZE 200

/** A motorised fader the hand moves gets no feedback until it has been still
 *  this long (ms). Then it is only moved when its target is more than
 *  MOTOR_SLACK (of 0-255) away from where the hand left it: a whole BPM
 *  on a short range, something else that moved it */
#define MOTOR_HOLD_MS 400
#define MOTOR_SLACK 2

static int midiValue(uchar value)
{
    return value == 255 ? 127 : value >> 1;
}

static uchar dmxFromMidi(int midi)
{
    midi = qBound(0, midi, 127);
    return midi == 127 ? 255 : uchar(midi << 1);
}

/** The playback targets that act on a slot (pbPage, slot) */
static bool isSlotTarget(const QString &target)
{
    static const QSet<QString> targets = {
        "playbackGo", "playbackBack", "playbackPauseBack", "playbackFlash", "playbackRelease",
        "playbackSelect", "playbackGoTo", "playbackFader", "playbackLiveTime" };
    return targets.contains(target);
}

/** The slot targets that a functionId (>= 0) drives instead, wherever the
 *  function is (the ...Function entry points of the playbacks) */
static bool isFunctionTarget(const QString &target)
{
    return isSlotTarget(target) && target != "playbackSelect" && target != "playbackFader" &&
           target != "playbackLiveTime";
}

/** The Live Time of a playback, or of the selected one */
static bool isLiveTimeTarget(const QString &target)
{
    return target == "playbackLiveTime" || target == "playbackSelectedLiveTime";
}

/** The zoneId of the group targets: -1 is "all groups" (release, next,
 *  previous), a deleted group drives nothing (its ID may be given to a new
 *  group) */
#define ALL_GROUPS -1
#define DELETED_GROUP -2

/** The functionId of the scene targets that drive the selected scene (the
 *  last one pressed): a deleted function is -1, so this one stays */
#define SELECTED_SCENE -2

/** (bancos) The groups, or the scenes, of a bank */
#define BANK_SIZE 8

/** The control $m is on: what comes from it */
static QString controlOf(const QVariantMap &m)
{
    return QStringList({ m.value("source").toString(), m.value("device").toString(), m.value("channel").toString(),
                         m.value("key").toString() }).join(QLatin1Char('\n'));
}

/** A scene, or one of its live controls */
static bool isSceneTarget(const QString &target)
{
    return target == "scene" || target == "sceneDimmer" || target == "sceneSpeed" ||
           target == "sceneSize" || target == "scenePhase";
}

/** A scene, or one of its live controls, on the selected scene */
static bool onSelectedScene(const QVariantMap &m)
{
    return isSceneTarget(m.value("target").toString()) && m.value("functionId", -1).toInt() == SELECTED_SCENE;
}

void ControlMapper::rangeOf(const QVariantMap &m, qreal &min, qreal &max, bool &invert)
{
    // (missing or not a number: the whole range)
    auto percent = [&m](const char *key, int fallback) {
        bool ok = false;
        const int value = m.value(key).toInt(&ok);
        return m.contains(key) && ok ? qBound(0, value, 100) : fallback;
    };
    min = percent("min", 0) / 100.0;
    max = percent("max", 100) / 100.0;
    invert = m.value("invert").toBool();
    if (min > max)
    {
        std::swap(min, max);
        invert = !invert;
    }
}

/** Keys that only make sense one way: a playback page button is on a page
 *  (pbPage -1, the current page, would do nothing) */
static void normalizeMapping(QVariantMap &m)
{
    if (m.value("target").toString() == "playbackPage" && m.value("pbPage", 0).toInt() < 0)
        m.insert("pbPage", 0);
    // (the music says where it is: no steps, nothing to meet)
    if (m.value("source").toString() == QLatin1String("audio"))
    {
        const QString mode = m.value("mode").toString();
        if (mode == QLatin1String("incremental") || mode.startsWith(QLatin1String("relative")))
            m.insert("mode", "absolute");
        m.insert("pickup", false);
    }
}

/*********************************************************************
 * The colours of the SHOW on the pads: what they need everywhere
 *********************************************************************/

/** The pads that keep their own colours: the safety and the health pilot */
static bool keepsOwnColours(const QString &target)
{
    return target == QLatin1String("armEffects") || target == QLatin1String("showStop") ||
           target == QLatin1String("recoverStopped") || target == QLatin1String("fadeToBlack") ||
           target == QLatin1String("health");
}

/** The buttons of a playback whose pad takes the colour of the playback */
static bool isSlotLedTarget(const QString &target)
{
    return target == QLatin1String("playbackGo") || target == QLatin1String("playbackBack") ||
           target == QLatin1String("playbackPauseBack") || target == QLatin1String("playbackFlash") ||
           target == QLatin1String("playbackRelease") || target == QLatin1String("playbackSelect");
}

/** The actions with no state: a linked pad lights full while held */
static bool heldLights(const QString &target)
{
    return target == QLatin1String("stopAll") || target == QLatin1String("tap") || target == QLatin1String("one") ||
           target == QLatin1String("beatgo");
}

/** Mapping $m drives what the button target $target drives (its mode, its
 *  time and the link of a LED aside) */
static bool sameTarget(const QVariantMap &m, const QVariantMap &target)
{
    const QString kind = target.value("target").toString();
    if (kind.isEmpty() || m.value("target").toString() != kind)
        return false;
    // (a scene button without its scene drives nothing)
    if (kind == QLatin1String("scene") && target.value("functionId", -1).toInt() < 0)
        return false;
    for (auto it = target.cbegin(); it != target.cend(); ++it)
    {
        const QString &key = it.key();
        if (key == QLatin1String("mode") || key == QLatin1String("time") || key == QLatin1String("fadeIn") ||
            key == QLatin1String("fadeOut") || key.startsWith(QLatin1String("led")))
            continue;
        // (the items of the SHOW come from JSON: their numbers are doubles)
        if (m.value(key).toString() != it.value().toString())
            return false;
    }
    return true;
}

/** The LED of $m is its own again (its colours stay) */
static void dropLink(QVariantMap &m)
{
    for (const char *key : { "ledFrom", "ledSection", "ledCell" })
        m.remove(key);
}

/** $colour in the LED keys of $m, a colour pad (LedColours::valuesFor).
 *  $fresh, a new link or a new control: its off takes the colour dim, and
 *  paused on an RGB pad without a way of its own pulses (else it would look
 *  like off); later, an off made dark («Apagado») stays dark. The fades only
 *  when it has a colour of its own for them. @return whether a key changed */
static bool paintLeds(QVariantMap &m, const QString &colour, bool fresh)
{
    const QVariantMap values = LedColours::valuesFor(m.value("controller").toString(), colour);
    if (values.isEmpty())
        return false;
    bool changed = false;
    auto put = [&m, &changed](const char *key, int value) {
        if (m.contains(key) && m.value(key).toInt() == value)
            return;
        m.insert(key, value);
        changed = true;
    };
    put("onValue", values.value("onValue").toInt());
    put("pausedValue", values.value("pausedValue").toInt());
    if (fresh || m.value("offValue").toInt() != 0)
        put("offValue", values.value("offValue").toInt());
    if (m.value("fadeValue", -1).toInt() >= 0)
        put("fadeValue", values.value("fadeValue").toInt());
    if (fresh && ControlMapper::isRgbPad(m) && m.value("pausedChannel").toInt() == 0)
        put("pausedChannel", 10);
    return changed;
}

ControlMapper::ControlMapper(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
    , m_lastId(0)
    , m_learnMode(false)
    , m_learnSourceOf(-1)
    , m_monitorSerial(0)
    , m_activity(0)
    , m_feedbackTimer(new QTimer(this))
    , m_namesPending(false)
    , m_revision(0)
    , m_ledResendMs(1000)
    , m_resumeLookMs(2500)
{
    // (first: QML reads the new revision)
    connect(this, &ControlMapper::mappingsChanged, this, [this]() { m_revision++; });
    // (none while another program has the keyboard: the same field, when it
    // comes back, still has what it said)
    if (qGuiApp != nullptr)
        connect(qGuiApp, &QGuiApplication::focusObjectChanged, this, [this](QObject *field) {
            if (field != nullptr && field != m_field)
                keepFieldText(field);
        });
    // the audio input is open only while a mapping follows the music
    connect(m_core->music(), &MusicLevels::moved, this, &ControlMapper::slotMusicMoved);
    // (queued: closing disarms them too, and nothing may start then)
    connect(m_core->safety(), &SafetyManager::armedChanged, this, &ControlMapper::slotMusicMoved, Qt::QueuedConnection);
    connect(m_core->messages(), &MessageSender::sent, this, [this](const QString &device, const QString &text, int value) {
        log("out", device, text, value);
    });
    connect(this, &ControlMapper::mappingsChanged, this, [this]() {
        // (closing, it goes before the groups, whose mappings change)
        if (m_core->music() != nullptr)
            m_core->music()->setMapped(std::any_of(m_mappings.cbegin(), m_mappings.cend(), [](const QVariantMap &m) {
                return m.value("source").toString() == QLatin1String("audio");
            }));
    });

    connect(m_core->doc()->inputOutputMap(), SIGNAL(inputValueChanged(quint32,quint32,uchar,QString)),
            this, SLOT(slotInputValueChanged(quint32,quint32,uchar,QString)));
    connect(m_core->doc()->inputOutputMap(), SIGNAL(universeAdded(quint32)), this, SLOT(slotUniversesChanged()));
    // a removed universe takes the input of its device with it
    connect(m_core->doc()->inputOutputMap(), SIGNAL(universeRemoved(quint32)), this, SLOT(slotUniversesChanged()));
    // (Parte 2 · 4: a MIDI controller that went, came back, doesn't open; a
    // new one plugged in. Then the devices are read again)
    connect(m_core->doc()->inputOutputMap(), SIGNAL(pluginConfigurationChanged(QString,bool)),
            this, SLOT(slotPluginConfigurationChanged(QString)));
    // opening a show adds its universes before it patches them: the devices
    // are read again once it is loaded
    connect(m_core->doc(), SIGNAL(loaded()), this, SIGNAL(devicesChanged()));
    connect(this, &ControlMapper::devicesChanged, this, &ControlMapper::updateClockOut);
    // the LEDs of a device go off before its universe goes
    if (m_core->io() != nullptr)
        connect(m_core->io(), &IOManager::universeAboutToBeRemoved, this, &ControlMapper::slotUniverseAboutToBeRemoved);

    // the functions and the groups deleted: their mappings drive nothing (a
    // new function or group may get their ID)
    connect(m_core->doc(), SIGNAL(functionRemoved(quint32)), this, SLOT(slotFunctionRemoved(quint32)));
    connect(m_core->doc(), SIGNAL(fixtureGroupRemoved(quint32)), this, SLOT(slotFixtureGroupRemoved(quint32)));
    // the actions of the cues of the cuelists, here in the GUI thread (they
    // come from the timer thread, after the frame of the cue)
    m_actionClock.start();
    connect(m_core->doc()->masterTimer(), SIGNAL(cueActions(quint32,quint32)),
            this, SLOT(slotCueActions(quint32,quint32)), Qt::QueuedConnection);
    if (m_core->zones() != nullptr)
        connect(m_core->zones(), &ZoneManager::rowsAboutToBeRemoved, this, &ControlMapper::slotZonesAboutToBeRemoved);
    // the faders of the SHOW follow their pages
    if (m_core->surface() != nullptr)
        connect(m_core->surface(), &ShowSurface::pagesChanged, this, &ControlMapper::slotSurfacePagesChanged);
    connect(m_core->surface(), &ShowSurface::cellsMoved, this, &ControlMapper::slotCellsMoved);

    // the LEDs and motor faders follow what they drive
    m_clock.start();
    m_feedbackTimer->setInterval(100);
    connect(m_feedbackTimer, &QTimer::timeout, this, &ControlMapper::slotFeedback);
    m_feedbackTimer->start();

    // the mappings on a slot of a playback page follow the page
    if (m_core->playbacks() != nullptr)
        connect(m_core->playbacks(), &PlaybackManager::pagesRenumbered,
                this, &ControlMapper::slotPlaybackPagesRenumbered);

    // the list names what each mapping drives: it follows renames (the
    // scenes, groups, palettes, fixture groups and mixers, the labels of the
    // SHOW faders, what a playback slot holds). Only edits: not what changes
    // while playing (levels, functions started)
    connect(m_core->doc(), SIGNAL(functionNameChanged(quint32)), this, SLOT(slotNamesChanged()));
    connect(m_core->doc(), SIGNAL(fixtureGroupChanged(quint32)), this, SLOT(slotNamesChanged()));
    if (m_core->palettes() != nullptr)
        connect(m_core->palettes(), &PaletteManager::palettesChanged, this, &ControlMapper::slotNamesChanged);
    if (m_core->playbacks() != nullptr)
        connect(m_core->playbacks(), &PlaybackManager::assignmentsChanged, this, &ControlMapper::slotNamesChanged);
    if (m_core->surface() != nullptr)
        connect(m_core->surface(), &ShowSurface::pagesChanged, this, &ControlMapper::slotNamesChanged);
    if (m_core->zones() != nullptr)
    {
        connect(m_core->zones(), &ZoneManager::countChanged, this, &ControlMapper::slotZonesChanged);
        connect(m_core->zones(), &ZoneManager::modelReset, this, &ControlMapper::slotZonesChanged);
        slotZonesChanged();
    }
}

ControlMapper::~ControlMapper()
{
}

/*********************************************************************
 * Devices
 *********************************************************************/

static QString kindOfPlugin(const QString &plugin)
{
    if (plugin.contains("MIDI", Qt::CaseInsensitive))
        return "midi";
    if (plugin.contains("OSC", Qt::CaseInsensitive))
        return "osc";
    return "dmx";
}

/** Parte 2 · 4: a device name without the number Windows puts before a
 *  second device of the same name: «2- APC mini mk2» is «APC mini mk2» */
static QString withoutNumber(const QString &name)
{
    static const QRegularExpression number(QStringLiteral("^\\d+-\\s*"));
    QString base = name;
    return base.remove(number);
}

/** Parte 2 · 4: what an enabled device's patches say of it (states of
 *  devices(), enabledDevices()) */
static void putState(QVariantMap &device, const QVariantMap &state)
{
    for (const char *key : { "waiting", "ledsWaiting", "openFailed", "reason", "alias" })
        device.insert(key, state.value(key));
}

/** Where the OSC device $name of $universe listens and sends its feedback:
 *  what the show says, else as the OSC plugin does */
static void putOscPorts(QVariantMap &device, InputOutputMap *io, quint32 universe, const QString &name)
{
    QMap<QString, QVariant> set = io->inputPatch(universe)->getPluginParameters();
    // (a QLC+ show has them in the feedback)
    if (OutputPatch *feedback = io->feedbackPatch(universe))
        set.insert(feedback->getPluginParameters());
    device.insert("inputPort", set.value("inputPort", 7700 + universe).toInt());
    device.insert("feedbackIP", set.value("feedbackIP", name == "127.0.0.1" ? name : QString()).toString());
    device.insert("feedbackPort", set.value("feedbackPort", 9000 + universe).toInt());
}

QVariantList ControlMapper::devices() const
{
    QVariantList list;
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    // (Parte 2 · 4: the enabled ones by their patches: their universe and
    // state; the port a controller uses as its own has no row: its row is
    // that controller's)
    const QList<QVariantMap> enabledList = enabledDevices();
    QHash<QString, QVariantMap> enabled;
    QSet<QString> aliasPorts;
    for (const QVariantMap &device : enabledList)
    {
        enabled.insert(device.value("key").toString(), device);
        if (device.value("alias").toString().isEmpty() == false)
            aliasPorts.insert(device.value("plugin").toString() + "|" + device.value("alias").toString());
    }
    QSet<QString> listed;
    for (const QString &plugin : io->inputPluginNames())
    {
        const QStringList lines = io->pluginInputs(plugin);
        const QStringList outputs = io->pluginOutputs(plugin);
        for (int line = 0; line < lines.count(); line++)
        {
            QString key = plugin + "|" + lines.at(line);
            if (aliasPorts.contains(key))
                continue;
            // (its patch: the enabled ones, read once above)
            const int universe = enabled.contains(key) ? enabled.value(key).value("universe").toInt() : -1;
            OutputPatch *feedback = universe >= 0 ? io->feedbackPatch(quint32(universe)) : nullptr;

            QVariantMap device;
            device.insert("key", key);
            device.insert("plugin", plugin);
            device.insert("name", lines.at(line));
            device.insert("kind", kindOfPlugin(plugin));
            device.insert("enabled", universe >= 0);
            device.insert("universe", universe);
            device.insert("feedback", feedback != nullptr && feedback->isPatched());
            device.insert("clock", enabled.value(key).value("clock").toBool());
            device.insert("canFeedback", outputs.contains(lines.at(line)) || kindOfPlugin(plugin) == "osc");
            device.insert("controller", controllerOf(lines.at(line)));
            if (universe >= 0 && kindOfPlugin(plugin) == "osc")
                putOscPorts(device, io, quint32(universe), lines.at(line));
            putState(device, universe >= 0 ? enabled.value(key) : QVariantMap({ { "waiting", false },
                                                                                { "ledsWaiting", false },
                                                                                { "openFailed", false },
                                                                                { "reason", QString() },
                                                                                { "alias", QString() } }));
            list.append(device);
            listed.insert(key);
        }
    }
    // Parte 2 · 4: an enabled device whose port isn't there (unplugged, a
    // show opened without it: it waits for it), or that uses a port of
    // another name as its own: its row all the same, with its universe and
    // its LEDs as they are
    for (const QVariantMap &state : enabledList)
    {
        const QString key = state.value("key").toString();
        if (listed.contains(key))
            continue;
        QVariantMap device = state;
        const QString kind = state.value("kind").toString();
        device.insert("canFeedback", state.value("feedback").toBool() || kind == "midi" || kind == "osc");
        list.append(device);
    }
    return sortDevices(list);
}

QList<QVariantMap> ControlMapper::enabledDevices() const
{
    QList<QVariantMap> list;
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    QSet<QString> seen;
    for (quint32 u = 0; u < io->universesCount(); u++)
    {
        InputPatch *input = io->inputPatch(u);
        if (input == nullptr || input->plugin() == nullptr || input->isPatched() == false)
            continue;
        const QString plugin = input->pluginName();
        // (the name its patch knows: no plugin is asked for its lines, the
        // pilot reads this every second. None: its line wasn't there when it
        // was set, and isn't one of the plugin's: no device)
        const QString name = input->lineName();
        if (name.isEmpty() || name == KInputNone)
            continue;
        const QString key = plugin + "|" + name;
        // (a device in two universes, a QLC+ show: the first one)
        if (seen.contains(key))
            continue;
        seen.insert(key);

        OutputPatch *feedback = io->feedbackPatch(u);
        const bool leds = feedback != nullptr && feedback->isPatched();
        const bool waiting = input->lineGone();
        const bool inputFailed = waiting == false && input->isOpen() == false;
        const bool ledsFailed = waiting == false && leds && feedback->lineGone() == false && feedback->isOpen() == false;
        QVariantMap device;
        device.insert("key", key);
        device.insert("plugin", plugin);
        device.insert("name", name);
        device.insert("kind", kindOfPlugin(plugin));
        device.insert("enabled", true);
        device.insert("universe", int(u));
        device.insert("feedback", leds);
        device.insert("clock", leds && kindOfPlugin(plugin) == "midi" &&
                               feedback->getPluginParameters().value(KParameterClock).toBool());
        device.insert("controller", controllerOf(name));
        device.insert("waiting", waiting);
        device.insert("ledsWaiting", waiting == false && leds && feedback->lineGone());
        device.insert("openFailed", inputFailed || ledsFailed);
        device.insert("reason", inputFailed ? QStringLiteral("input") : ledsFailed ? QStringLiteral("leds") : QString());
        device.insert("alias", input->lineAlias());
        list.append(device);
    }
    return list;
}

QString ControlMapper::statusOf(const QVariantMap &device)
{
    if (device.value("waiting").toBool())
        return QStringLiteral("gone");
    if (device.value("openFailed").toBool())
        return QStringLiteral("failed");
    if (device.value("ledsWaiting").toBool())
        return QStringLiteral("ledsWaiting");
    return QStringLiteral("ok");
}

bool ControlMapper::findsPortsByItself(const QString &plugin) const
{
    return MidiWatcher::findsPortsByItself(m_core->doc()->ioPluginCache()->plugin(plugin));
}

QVariantList ControlMapper::deviceStates() const
{
    QVariantList list;
    const QHash<QString, int> mapped = mappedDevices();
    QHash<QString, bool> watched;
    for (const QVariantMap &device : enabledDevices())
    {
        const QString key = device.value("key").toString();
        const QString plugin = device.value("plugin").toString();
        if (watched.contains(plugin) == false)
            watched.insert(plugin, findsPortsByItself(plugin));
        QVariantMap state = device;
        state.remove("enabled");
        state.remove("feedback");
        state.insert("mappings", mapped.value(key));
        state.insert("state", device.value("waiting").toBool()      ? QStringLiteral("gone")
                              : device.value("openFailed").toBool() ? QStringLiteral("failed")
                                                                    : QStringLiteral("ok"));
        state.insert("since", m_presence.value(key).since);
        state.insert("watched", watched.value(plugin));
        list.append(state);
    }
    return list;
}

QVariantList ControlMapper::sortDevices(const QVariantList &devices)
{
    auto rank = [](const QVariantMap &device) {
        const QString kind = device.value("kind").toString();
        return kind == "midi" ? 0 : kind == "osc" ? 1 : 2;
    };
    QList<QVariantMap> list;
    for (const QVariant &v : devices)
    {
        QVariantMap device = v.toMap();
        const bool controller = rank(device) < 2 || device.value("enabled").toBool();
        device.insert("group", controller ? QStringLiteral("controllers") : QStringLiteral("dmx"));
        list.append(device);
    }
    std::stable_sort(list.begin(), list.end(), [&rank](const QVariantMap &a, const QVariantMap &b) {
        const bool aFirst = a.value("group").toString() == QLatin1String("controllers");
        const bool bFirst = b.value("group").toString() == QLatin1String("controllers");
        if (aFirst != bFirst)
            return aFirst;
        return aFirst && rank(a) < rank(b);
    });

    QVariantList sorted;
    for (const QVariantMap &device : std::as_const(list))
        sorted.append(device);
    return sorted;
}

QString ControlMapper::controllerOf(const QString &deviceName)
{
    QString name = deviceName.toLower().remove(' ').remove('_').remove('-');
    // the second port of the APC mini mk2 only plays notes (Note mode)
    if (name.startsWith("midiin2") || name.startsWith("midiout2") || name.contains("notes"))
        return QString();
    if (name.contains("apcmini"))
        return name.contains("mk2") || name.contains("mkii") ? "apcmini2" : "apcmini";
    // the first APC40 speaks another protocol: not mapped
    if (name.contains("apc40"))
        return name.contains("mk2") || name.contains("mkii") ? "apc40mk2" : QString();
    // (its first USB port alone takes colours: not the others, nor Bluetooth)
    if (withoutNumber(deviceName).compare(QLatin1String("SMC-PAD"), Qt::CaseInsensitive) == 0)
        return "smcpad";
    return QString();
}

QVariantMap ControlMapper::controllerDefaults(const QString &source, const QString &device, quint32 channel, bool leds)
{
    // a known controller: its LED colours (green when on, blinking when paused)
    QVariantMap props;
    const QString controller = source == "midi" ? controllerOf(device.section('|', 1)) : QString();
    if (controller.isEmpty())
        return props;
    props.insert("controller", controller);
    if (leds)
    {
        // RGB pads take a colour (the velocity) and a behaviour (the
        // MIDI channel); the other buttons have one LED: 1 on, 2 blinking
        int on = 1, onChannel = 0, paused = 2, pausedChannel = 0;
        if (isRgbPad({ { "source", source }, { "channel", channel }, { "controller", controller } }))
        {
            // green (at 100 %, solid on the APC40 mkII), pulsing when paused
            on = 21; onChannel = controller == "apc40mk2" ? 1 : 7; paused = 21; pausedChannel = 10;
        }
        props.insert("onValue", on);
        props.insert("onChannel", onChannel);
        props.insert("pausedValue", paused);
        props.insert("pausedChannel", pausedChannel);
        props.insert("offValue", 0);
        props.insert("offChannel", 0);
    }
    return props;
}

/** Adds one mapping of a template: its target, its input channel and its own keys */
typedef std::function<void(const QString &target, quint32 channel, const QVariantMap &props)> TemplateAdd;

/** A note or a CC as a QLC+ input channel, with the MIDI channel (0-based) in the top bits */
static quint32 midiNote(int note, int midiChannel = 0)
{
    return (quint32(midiChannel) << 12) | quint32(128 + note);
}

static quint32 midiCC(int cc, int midiChannel = 0)
{
    return (quint32(midiChannel) << 12) | quint32(cc);
}

/** The LEDs of a button: the velocity of each state and its MIDI channel
 *  (1-based, 0: the one of the control) */
static QVariantMap ledsOf(int on, int onChannel, int paused, int pausedChannel, int off, int offChannel)
{
    return { { "onValue", on }, { "onChannel", onChannel }, { "pausedValue", paused },
             { "pausedChannel", pausedChannel }, { "offValue", off }, { "offChannel", offChannel } };
}

/** $map with the keys of $more */
static QVariantMap with(QVariantMap map, const QVariantMap &more)
{
    for (auto it = more.cbegin(); it != more.cend(); ++it)
        map.insert(it.key(), it.value());
    return map;
}

/** APC mini and mk2, layout "groups": a column of pads per group, its fader
 *  and the button under the pads that releases it */
static void groupsTemplate(ZoneManager *zones, bool mk2, const TemplateAdd &add)
{
    // the LEDs: APC mini green 1, green blink 2, yellow 5; mk2 a palette of
    // colours, the MIDI channel sets the brightness (1 dim, 7 full, 10 pulse)
    const QVariantMap padColours = mk2 ? ledsOf(21, 7, 21, 10, 13, 1) : ledsOf(1, 0, 2, 0, 5, 0);
    const QVariantMap buttonLeds = ledsOf(1, 0, 2, 0, 0, 0);

    // (bancos) all of them follow the banks; with Shift, a pad flashes its
    // scene and a fader is the speed of its group. The faders have no motor:
    // they pick the level up
    const QVariantMap fader = { { "pickup", true }, { "feedback", false }, { "bank", true } };

    // pads: a column per group, its scenes from the top row
    int groups = qMin(8, zones->count());
    for (int col = 0; col < groups; col++)
    {
        int zoneId = int(zones->zone(col)->id());
        for (int row = 0; row < 8; row++)
        {
            const quint32 pad = midiNote((7 - row) * 8 + col);
            const QVariantMap scene = with(padColours, { { "zoneId", zoneId }, { "index", row }, { "bank", true } });
            add("sceneIndex", pad, scene);
            add("sceneIndex", pad, with(scene, { { "shift", true }, { "mode", "flash" } }));
        }
        // its fader and the button under the pads
        add("groupMaster", midiCC(48 + col), with(fader, { { "zoneId", zoneId } }));
        add("groupSpeed", midiCC(48 + col), with(fader, { { "zoneId", zoneId }, { "shift", true } }));
        add("groupRelease", midiNote((mk2 ? 100 : 64) + col), with(buttonLeds, { { "zoneId", zoneId }, { "bank", true } }));
    }
    add("grandMaster", midiCC(56), { { "feedback", false } });

    // the buttons on the right, from the top; Blackout (the first) and Stop
    // all (the last) with Shift
    const QStringList right = { "bankGroups", "bankScenes", "pauseAll", "tap", "beatgo", "groupPrevious", "groupNext", "mixerFlash" };
    const int first = mk2 ? 112 : 82;
    for (int i = 0; i < right.count(); i++)
        add(right.at(i), midiNote(first + i), with(buttonLeds, { { "zoneId", -1 }, { "mixerId", -1 } }));
    add("blackout", midiNote(first), with(buttonLeds, { { "shift", true } }));
    add("stopAll", midiNote(first + 7), with(buttonLeds, { { "shift", true } }));
    add("shift", midiNote(mk2 ? 122 : 98), { { "feedback", false } });
}

/** SMC-PAD, layout "groups": a column of 4 pads per group (its scenes from the
 *  top, 5 to 8 with Shift), the groups 1-4 with PAD BANK lit and 5-8 without
 *  it, as it is plugged in; a knob per group. Its buttons have no light */
static void padsTemplate(ZoneManager *zones, const TemplateAdd &add)
{
    const QVariantMap colours = ledsOf(21, 7, 21, 10, 13, 1);
    const QVariantMap dark = { { "feedback", false } };
    const int groups = qMin(8, zones->count());
    for (int g = 0; g < groups; g++)
    {
        const QVariantMap group = { { "zoneId", int(zones->zone(g)->id()) }, { "bank", true } };
        const int bottom = (g < 4 ? 52 : 20) + g % 4;
        for (int row = 0; row < 4; row++)
        {
            // (its pads send on MIDI channel 10)
            const quint32 pad = midiNote(bottom + (3 - row) * 4, 9);
            const QVariantMap scene = with(colours, group);
            add("sceneIndex", pad, with(scene, { { "index", row } }));
            add("sceneIndex", pad, with(scene, { { "index", row + 4 }, { "shift", true } }));
        }
        const QVariantMap knob = with(with(group, dark), { { "pickup", true } });
        add("groupMaster", midiCC(30 + g), knob);
        add("groupSpeed", midiCC(30 + g), with(knob, { { "shift", true } }));
    }
    const QStringList buttons = { "bankGroups", "bankScenes", "beatgo", "stopAll", "shift" };
    for (int i = 0; i < buttons.count(); i++)
        add(buttons.at(i), midiCC(25 + i), dark);
    add("tap", midiCC(27), with(dark, { { "shift", true } }));
    add("blackout", midiCC(28), with(dark, { { "shift", true } }));
}

/** APC mini and mk2, layout "playbacks": a column per playback (slots 1-8
 *  of the current playback page) */
static void miniPlaybacksTemplate(bool mk2, const TemplateAdd &add)
{
    // the LEDs, on / paused / off. APC mini: 1 green, 2 green blinking,
    // 3 red, 4 red blinking, 5 yellow. mk2: the colour is the velocity
    // (21 green, 13 yellow, 9 orange, 3 white, 45 blue), the MIDI channel the
    // behaviour (2: 25 %, 7: 100 %, 10: pulsing, 14: blinking)
    const QVariantMap go = mk2 ? ledsOf(21, 7, 21, 10, 13, 2) : ledsOf(1, 0, 2, 0, 5, 0);
    const QVariantMap pauseBack = mk2 ? ledsOf(9, 7, 9, 14, 0, 0) : ledsOf(3, 0, 4, 0, 0, 0);
    const QVariantMap flash = mk2 ? ledsOf(3, 7, 3, 7, 3, 2) : ledsOf(5, 0, 5, 0, 0, 0);
    // a cue: on while it plays, "paused" when the next GO plays it, off for
    // the other cues (dark when the list has no such cue)
    const QVariantMap cue = mk2 ? ledsOf(21, 7, 21, 10, 45, 2) : ledsOf(1, 0, 2, 0, 5, 0);
    // the round buttons have a single LED
    const QVariantMap buttonLeds = ledsOf(1, 0, 2, 0, 0, 0);
    // the faders have no motor: they pick the level up
    const QVariantMap fader = { { "pickup", true }, { "feedback", false } };

    // (the playback targets follow the current page: pbPage -1, their default)
    for (int col = 0; col < 8; col++)
    {
        const QVariantMap slot = { { "slot", col } };
        add("playbackFader", midiCC(48 + col), with(fader, slot));
        // the pads from the bottom row: GO, Pause/Back, Flash, then the first
        // 5 cues with cue 1 on the top row
        add("playbackGo", midiNote(col), with(go, slot));
        add("playbackPauseBack", midiNote(8 + col), with(pauseBack, slot));
        add("playbackFlash", midiNote(16 + col), with(flash, slot));
        for (int r = 0; r < 5; r++)
            add("playbackGoTo", midiNote((7 - r) * 8 + col), with(cue, { { "slot", col }, { "cue", r } }));
        // the button under the pads
        add("playbackRelease", midiNote((mk2 ? 100 : 64) + col), with(buttonLeds, slot));
    }
    add("grandMaster", midiCC(56), fader);

    // the buttons on the right, from the top; Blackout and Stop all with Shift
    const QStringList right = { "playbackPagePrevious", "playbackPageNext", "playbackMainGo", "playbackMainBack",
                                "blackout", "tap", "beatgo", "stopAll" };
    for (int i = 0; i < right.count(); i++)
        add(right.at(i), midiNote((mk2 ? 112 : 82) + i),
            with(buttonLeds, { { "shift", right.at(i) == "blackout" || right.at(i) == "stopAll" } }));
    add("shift", midiNote(mk2 ? 122 : 98), { { "feedback", false } });
}

/** APC40 mkII (Ableton mode), layout "playbacks": a track per playback
 *  (slots 1-8 of the current page), the clip grid on their first 5 cues, the
 *  scene buttons on the pages, the device knobs on slots 9-16 and the track
 *  knobs on the masters of the first 8 groups */
static void apc40PlaybacksTemplate(ZoneManager *zones, const TemplateAdd &add)
{
    // the RGB pads, the colour the velocity and the way the MIDI channel (1
    // solid, 10 pulsing): a cue green, pulsing green when it is the next one,
    // dim blue the others; a page green, the others dim blue
    const QVariantMap cue = ledsOf(21, 1, 21, 10, 46, 1);
    const QVariantMap page = ledsOf(21, 1, 21, 1, 46, 1);
    // the single LEDs: on (fading too), off; Clip Stop also blinks
    const QVariantMap lit = ledsOf(1, 0, 1, 0, 0, 0);
    const QVariantMap blinking = ledsOf(1, 0, 2, 0, 0, 0);
    const QVariantMap noLed = { { "feedback", false } };
    // the faders have no motor: they pick the level up
    const QVariantMap fader = { { "pickup", true }, { "feedback", false } };

    for (int c = 0; c < 8; c++)
    {
        // each track sends on its own MIDI channel
        const QVariantMap slot = { { "slot", c } };
        add("playbackFader", midiCC(7, c), with(fader, slot));
        add("playbackGo", midiNote(50, c), with(lit, slot));            // activator (track number)
        add("playbackPauseBack", midiNote(49, c), with(lit, slot));     // solo
        add("playbackFlash", midiNote(48, c), with(lit, slot));         // record arm
        add("playbackSelect", midiNote(51, c), with(lit, slot));        // track select
        add("playbackRelease", midiNote(52, c), with(blinking, slot));  // clip stop
        // the clip grid: cue 1 on the top row (notes 32-39)
        for (int r = 0; r < 5; r++)
            add("playbackGoTo", midiNote(32 - 8 * r + c), with(cue, { { "slot", c }, { "cue", r } }));
        // the device knobs: slots 9-16, their rings follow the level (and the page)
        add("playbackFader", midiCC(16 + c), { { "slot", 8 + c }, { "feedback", true } });
    }
    add("grandMaster", midiCC(14), fader);

    // the scene buttons: the first 5 pages (dark past the last page)
    for (int i = 0; i < 5; i++)
        add("playbackPage", midiNote(82 + i), with(page, { { "pbPage", i } }));

    add("playbackPagePrevious", midiNote(97), noLed);                    // bank left
    add("playbackPageNext", midiNote(96), noLed);                        // bank right
    add("groupPrevious", midiNote(94), with(noLed, { { "zoneId", -1 } })); // bank up
    add("groupNext", midiNote(95), with(noLed, { { "zoneId", -1 } }));     // bank down
    add("playbackReleaseAll", midiNote(81), noLed);                      // stop all clips
    add("playbackMainGo", midiNote(91), lit);                            // play
    add("playbackMainBack", midiNote(93), lit);                          // record
    add("blackout", midiNote(102), lit);                                 // session
    add("beatgo", midiNote(90), lit);                                    // metronome
    add("tap", midiNote(99), noLed);                                     // tap tempo
    // the footswitch: a CC, 127 pressed and 0 released (a button)
    add("playbackMainGo", midiCC(64), noLed);
    // the tempo knob: an encoder in two's complement, about 1 BPM a step
    add("bpm", midiCC(13), { { "mode", "relative2c" }, { "step", 2 }, { "feedback", false } });

    // the track knobs: the masters of the first 8 groups (the rings follow them)
    const int groups = qMin(8, zones->count());
    for (int i = 0; i < groups; i++)
        add("groupMaster", midiCC(48 + i), { { "zoneId", int(zones->zone(i)->id()) }, { "feedback", true } });
}

void ControlMapper::clearDevice(const QString &deviceKey)
{
    for (int i = m_mappings.count() - 1; i >= 0; i--)
    {
        const QVariantMap m = m_mappings.at(i);
        if (m.value("device").toString() != deviceKey)
            continue;
        lightOff(m);
        const int id = m.value("id").toInt();
        m_pressed.remove(id);
        m_animatedLed.remove(id);
        m_unpainted.remove(id);
        m_applied.remove(id);
        m_physical.remove(id);
        m_touch.remove(id);
        m_mappings.removeAt(i);
        if (id == m_learnSourceOf)
            dropPendingLearn();
    }
}

int ControlMapper::applyTemplate(const QString &deviceKey, const QString &controller, const QString &layout)
{
    const bool mini = controller == "apcmini" || controller == "apcmini2";
    const bool known = layout == "groups" ? mini || controller == "smcpad"
                     : layout == "playbacks" ? mini || controller == "apc40mk2"
                     : false;
    if (known == false)
        return 0;

    clearDevice(deviceKey);

    int made = 0;
    const TemplateAdd add = [&](const QString &target, quint32 channel, const QVariantMap &props) {
        QVariantMap m = defaultsFor(target);
        m.insert("source", "midi");
        m.insert("device", deviceKey);
        m.insert("controller", controller);
        m.insert("channel", channel);
        for (auto it = props.cbegin(); it != props.cend(); ++it)
            m.insert(it.key(), it.value());
        m.insert("id", ++m_lastId);
        m_mappings.append(m);
        made++;
    };

    const bool mk2 = controller == "apcmini2";
    if (controller == "smcpad")
        padsTemplate(m_core->zones(), add);
    else if (layout == "groups")
        groupsTemplate(m_core->zones(), mk2, add);
    else if (mini)
        miniPlaybacksTemplate(mk2, add);
    else
        apc40PlaybacksTemplate(m_core->zones(), add);

    // its LEDs get ready (and are all sent again)
    initControllers();
    m_core->doc()->setModified();
    emit mappingsChanged();
    return made;
}

/** The keys added after 1.0 are not saved at their default value: a show
 *  that doesn't use them saves as it did (the link of a LED to a colour of
 *  the SHOW: none) */
static bool unsavedDefault(const QString &key, const QVariant &value)
{
    static const QHash<QString, QVariant> defaults = {
        { "fadeValue", -1 }, { "fadeChannel", 0 },
        { "ledFrom", QString() }, { "ledSection", QString() }, { "ledCell", -1 },
        { "shift", false }, { "bank", false } };
    const auto it = defaults.constFind(key);
    if (it == defaults.constEnd())
        return false;
    if (it.value().typeId() == QMetaType::QString)
        return value.toString() == it.value().toString();
    return value.toInt() == it.value().toInt();
}

/** $mappings as the show saves them */
static void writeMappings(QXmlStreamWriter *doc, const QList<QVariantMap> &mappings)
{
    doc->writeStartElement(KXMLDTCMappings);
    for (const QVariantMap &m : mappings)
    {
        doc->writeStartElement(KXMLDTCMapping);
        for (auto it = m.cbegin(); it != m.cend(); ++it)
        {
            if (unsavedDefault(it.key(), it.value()))
                continue;
            QVariant v = it.value();
            doc->writeAttribute(it.key(), v.typeId() == QMetaType::Bool ? (v.toBool() ? "true" : "false")
                                                                        : v.toString());
        }
        doc->writeEndElement();
    }
    doc->writeEndElement();
}

/** What the mappings of a template are on, and its name in the show it is from */
struct TemplateName
{
    QString kind;
    QString id;
    QString name;
    QString type;
};

/** @return why $url isn't a template (empty: it is), its $mappings and their $names */
static QString readTemplate(const QUrl &url, QByteArray *mappings, QList<TemplateName> *names)
{
    QFile file(url.isLocalFile() ? url.toLocalFile() : url.toString());
    if (file.open(QIODevice::ReadOnly) == false)
        return ControlMapper::tr("Can't read %1").arg(QFileInfo(file).fileName());
    QXmlStreamReader reader(&file);
    if (reader.readNextStartElement() && reader.name() == KXMLDTCMappingTemplate)
    {
        while (reader.readNextStartElement())
        {
            if (reader.name() == KXMLDTCMappings)
            {
                *mappings = QlcExchange::copyElement(reader);
                continue;
            }
            const QXmlStreamAttributes attrs = reader.attributes();
            names->append({ reader.name().toString(), attrs.value("ID").toString(), attrs.value("Name").toString(),
                            attrs.value("Type").toString() });
            reader.skipCurrentElement();
        }
    }
    if (reader.hasError() || mappings->count("<Mapping ") == 0)
        return ControlMapper::tr("%1 is not a mapping template").arg(QFileInfo(file).fileName());
    return QString();
}

/** What the control $cell of the section $sectionId of the SHOW is, by the names
 *  of what it drives: a show made alike has its ID on another thing */
static QString cellText(const DtcCore *core, const QString &sectionId, int cell)
{
    const ShowSurface *surface = core->surface();
    int page = 0;
    while (page < surface->pageCount() && surface->section(page, sectionId).isEmpty())
        page++;
    const QVariantMap item = surface->item(page, sectionId, cell);
    QStringList text({ surface->section(page, sectionId).value("type").toString(), item.value("label").toString() });
    for (const QVariant &v : QVariantList({ item }) + ShowSurface::faderTargets(item))
    {
        const QVariantMap part = v.toMap();
        auto idOf = [&part](const char *key) { return quint32(part.value(key, -1).toInt()); };
        const Function *function = core->doc()->function(idOf("functionId"));
        const Zone *zone = core->zones()->zoneById(idOf("zoneId"));
        text << part.value("action").toString() << part.value("target").toString()
             << (function != nullptr ? function->name() : QString()) << (zone != nullptr ? zone->name() : QString());
        for (const char *key : { "groupId", "mixerId" })
            if (const FixtureGroup *group = core->doc()->fixtureGroup(idOf(key)))
                text << group->name();
    }
    return text.join('/');
}

QString ControlMapper::saveTemplate(const QString &deviceKey, const QUrl &url) const
{
    QList<QVariantMap> mine;
    for (QVariantMap m : m_mappings)
    {
        if (m.value("device").toString() != deviceKey)
            continue;
        // (it is for any device: the name of this one stays here)
        m.insert("device", QString());
        mine.append(m);
    }
    if (mine.isEmpty())
        return tr("Nothing is mapped on this device yet");

    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly) == false)
        return tr("Can't write %1: %2").arg(QFileInfo(path).fileName(), file.errorString());
    QXmlStreamWriter doc(&file);
    doc.setAutoFormatting(true);
    doc.writeStartDocument();
    doc.writeStartElement(KXMLDTCMappingTemplate);
    doc.writeAttribute("Version", "1");
    QSet<QString> named;
    auto name = [&doc, &named](const QString &kind, const QString &id, const QString &text, const QString &type = QString()) {
        if (named.contains(kind + id))
            return;
        named.insert(kind + id);
        doc.writeStartElement(kind);
        doc.writeAttribute("ID", id);
        doc.writeAttribute("Name", text);
        if (type.isEmpty() == false)
            doc.writeAttribute("Type", type);
        doc.writeEndElement();
    };
    const ShowSurface *surface = m_core->surface();
    for (const QVariantMap &m : std::as_const(mine))
    {
        auto idOf = [&m](const char *key) { return m.value(key, -1).toInt(); };
        if (const Function *f = m_core->doc()->function(quint32(idOf("functionId"))))
            name("Function", QString::number(f->id()), f->name(), Function::typeToString(f->type()));
        if (const Zone *zone = m_core->zones()->zoneById(quint32(idOf("zoneId"))))
            name("Zone", QString::number(zone->id()), zone->name());
        for (const char *key : { "groupId", "mixerId" })
            if (const FixtureGroup *group = m_core->doc()->fixtureGroup(quint32(idOf(key))))
                name("Group", QString::number(group->id()), group->name());
        const QVariantMap palette = m_core->palettes()->palette(idOf("paletteId"));
        if (palette.isEmpty() == false)
            name("Palette", QString::number(idOf("paletteId")), palette.value("name").toString(), palette.value("type").toString());
        // (its SHOW: all its pages, to know it again)
        const bool onShow = m.contains("section") || m.contains("showPageId") || m.contains("ledSection");
        for (int i = 0; onShow && i < surface->pageCount(); i++)
            name("Page", surface->pageId(i), surface->pages().at(i).toMap().value("name").toString());
        for (const auto &[section, cell] : { qMakePair("section", "cell"), qMakePair("ledSection", "ledCell") })
        {
            const QString id = m.value(section).toString();
            if (id.isEmpty() == false)
                name("Cell", id + ' ' + QString::number(idOf(cell)), cellText(m_core, id, idOf(cell)));
        }
    }
    writeMappings(&doc, mine);
    doc.writeEndElement();
    doc.writeEndDocument();
    if (file.commit() == false)
        return tr("Can't write %1: %2").arg(QFileInfo(path).fileName(), file.errorString());
    return QString();
}

QVariantMap ControlMapper::templateInfo(const QUrl &url) const
{
    QByteArray mappings;
    QList<TemplateName> names;
    const QString error = readTemplate(url, &mappings, &names);
    return { { "error", error },
             { "name", QFileInfo(url.isLocalFile() ? url.toLocalFile() : url.toString()).completeBaseName() },
             { "count", int(mappings.count("<Mapping ")) } };
}

QVariantMap ControlMapper::applyTemplateFile(const QString &deviceKey, const QUrl &url)
{
    QByteArray mappings;
    QList<TemplateName> names;
    const QString error = readTemplate(url, &mappings, &names);
    if (error.isEmpty() == false)
        return { { "error", error }, { "made", 0 }, { "missing", 0 } };

    // each thing: the one with its name here (a scene of its type first)
    ShowParts::Ids ids;
    ids.device = deviceKey;
    const ShowSurface *surface = m_core->surface();
    int same = 0;
    int pages = 0;
    for (const TemplateName &n : std::as_const(names))
    {
        const int id = n.id.toInt();
        if (n.kind == QLatin1String("Function"))
        {
            for (const Function *f : m_core->doc()->functions())
                if (f->isVisible() && f->name() == n.name &&
                    (ids.functions.contains(id) == false || Function::typeToString(f->type()) == n.type))
                    ids.functions.insert(id, int(f->id()));
        }
        else if (n.kind == QLatin1String("Zone"))
        {
            for (int i = m_core->zones()->count() - 1; i >= 0; i--)
                if (m_core->zones()->zone(i)->name() == n.name)
                    ids.zones.insert(id, int(m_core->zones()->zone(i)->id()));
        }
        else if (n.kind == QLatin1String("Group"))
        {
            for (const FixtureGroup *group : m_core->doc()->fixtureGroups())
                if (group->name() == n.name && ids.groups.contains(id) == false)
                    ids.groups.insert(id, int(group->id()));
        }
        else if (n.kind == QLatin1String("Palette"))
        {
            for (const QVariant &v : m_core->palettes()->palettes())
                if (v.toMap().value("name") == n.name && v.toMap().value("type") == n.type)
                    ids.palettes.insert(id, v.toMap().value("id").toInt());
        }
        else if (n.kind == QLatin1String("Page"))
        {
            pages++;
            for (int i = surface->pageCount() - 1; i >= 0; i--)
            {
                if (surface->pages().at(i).toMap().value("name").toString() != n.name)
                    continue;
                ids.pages.insert(n.id, surface->pageId(i));
                same += surface->pageId(i) == n.id ? 1 : 0;
            }
        }
        else if (n.kind == QLatin1String("Cell") &&
                 cellText(m_core, n.id.section(' ', 0, 0), n.id.section(' ', 1).toInt()) != n.name)
        {
            ids.otherCells.insert(n.id);
        }
    }
    // the SHOW it is from (or a copy of it): its sections are the ones here
    if (pages > 0 && same == pages)
        ids.surfaceShift = 0;

    clearDevice(deviceKey);
    const int before = int(m_mappings.count());
    QXmlStreamReader reader(ShowParts::translated(mappings, ids));
    if (reader.readNextStartElement())
        loadXML(reader, true);
    initControllers();
    m_core->doc()->setModified();
    return { { "error", QString() }, { "made", int(m_mappings.count()) - before }, { "missing", ids.missing } };
}

QList<QByteArray> ControlMapper::modeMessages(const QString &controller)
{
    // the APC mini mk2: Session mode (00; 01 is Note mode, 02 Drum mode)
    if (controller == "apcmini2")
        return { QByteArray::fromHex("F0 47 7F 4F 62 00 01 00 F7") };
    // the APC40 mkII: Ableton mode (the message of the QLC+ MIDI template)
    if (controller == "apc40mk2")
        return { QByteArray::fromHex("F0 47 7F 29 60 00 04 41 09 00 05 F7") };
    return {};
}

bool ControlMapper::isReadyController(const QVariantMap &device)
{
    // (Parte 2 · 4: not while it waits for its port, nor its LEDs for theirs:
    // it gets ready when they come)
    return device.value("kind").toString() == "midi" && device.value("enabled").toBool() &&
           device.value("feedback").toBool() && device.value("controller").toString().isEmpty() == false &&
           device.value("waiting").toBool() == false && device.value("ledsWaiting").toBool() == false;
}

void ControlMapper::readyController(const QVariantMap &device, bool again)
{
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    const QString key = device.value("key").toString();
    const QString controller = device.value("controller").toString();
    const quint32 universe = device.value("universe").toUInt();
    OutputPatch *patch = io->feedbackPatch(universe);
    if (patch == nullptr || patch->isPatched() == false)
        return;

    // (its colours have messages of their own)
    if (controller == QLatin1String("smcpad"))
    {
        padLights(key)->start(again);
        return;
    }

    // the APCs ignore note offs: an LED goes dark with a note on at 0
    patch->setPluginParameter("MIDISendNoteOff", false);

    // the mode its mappings use. The APC40 mkII: the QLC+ MIDI template
    // sends it when the output opens; again, without reopening the port,
    // on "Get ready" (switched off and on, it lost it). Parte 2 · 4: a plugin
    // that keeps its ports open (the MIDI one on Windows) never opens it
    // again for that: the template is kept for its next real opening, and
    // the message is sent here every time it gets ready
    const bool keepsOpen = patch->plugin() != nullptr && patch->plugin()->property(KPluginKeepsOpenLines).toBool();
    bool modeSent = false;
    if (controller == "apc40mk2")
    {
        const QString ableton = QStringLiteral("APC40 Mk2 Ableton mode");
        if (patch->getPluginParameters().value("initmessage").toString() != ableton)
        {
            patch->setPluginParameter("initmessage", ableton);
            if (keepsOpen == false)
                modeSent = patch->reconnect();
        }
    }
    if (modeSent == false && (controller == "apcmini2" || again || (controller == "apc40mk2" && keepsOpen)))
    {
        // (the mk2 every time: one left in Note or Drum mode works as it is)
        const QList<QByteArray> messages = modeMessages(controller);
        for (const QByteArray &message : messages)
            patch->sendSysEx(message);
        modeSent = messages.isEmpty() == false;
    }
    if (modeSent)
        log("out", key, controller == "apc40mk2" ? tr("SysEx · Ableton mode") : tr("SysEx · Session mode"), 0);

    if (controller == "apc40mk2")
    {
        // the rings of the track and device knobs: a single dot
        for (quint32 cc = 56; cc <= 63; cc++)
            io->sendFeedBack(universe, cc, dmxFromMidi(1), QVariant());
        for (quint32 cc = 24; cc <= 31; cc++)
            io->sendFeedBack(universe, cc, dmxFromMidi(1), QVariant());
    }
}

void ControlMapper::initControllers()
{
    // Parte 2 · 4 (D4): a controller of the show that waits, whose port is
    // there under the name Windows gives a second one, takes it
    QHash<QString, QString> aliased;
    QSet<QString> midiPlugins;
    for (const QVariantMap &device : enabledDevices())
    {
        if (device.value("kind").toString() == QLatin1String("midi") && device.value("waiting").toBool())
            midiPlugins.insert(device.value("plugin").toString());
    }
    for (const QString &plugin : std::as_const(midiPlugins))
        aliased.insert(lookForAliases(plugin));

    // (Parte 2 · 4: the devices from their patches, not the lines of every
    // plugin)
    const QList<QVariantMap> devices = enabledDevices();
    for (const QVariantMap &device : devices)
    {
        if (isReadyController(device))
            readyController(device, false);
    }
    // everything is sent again on the next tick
    m_sentFeedback.clear();
    // (what each device is now, told from now on when it changes)
    rebuildPresence();
    for (const QVariantMap &device : devices)
    {
        const QString key = device.value("key").toString();
        if (aliased.contains(key))
        {
            const QString name = device.value("name").toString();
            emit controllerChanged(name, QStringLiteral("alias"), 0, key,
                                   tr("%1 connected as «%2»").arg(name, aliased.value(key)));
        }
    }
}

void ControlMapper::refreshController(const QString &deviceKey)
{
    // (Parte 2 · 4: the MIDI ports by their names first, cheap: a port that
    // came before it since the last look gave its number to another one,
    // which its patch would open as its own)
    if (m_core->io() != nullptr && m_core->io()->midiWatcher() != nullptr)
        m_core->io()->midiWatcher()->checkNow(false);
    auto find = [this, &deviceKey]() {
        for (const QVariantMap &device : enabledDevices())
        {
            if (device.value("key").toString() == deviceKey)
                return device;
        }
        return QVariantMap();
    };
    QVariantMap device = find();
    if (device.isEmpty() || isReadyController(device) == false)
        return;
    // (Parte 2 · 4: its own ports closed and opened again, a moment: a handle
    // that died with its name still there; no other port)
    reopenPorts(device);
    device = find();
    if (device.isEmpty() || isReadyController(device) == false || statusOf(device) != QLatin1String("ok"))
    {
        // (it didn't open again: said)
        if (device.isEmpty() == false)
            transition(device, device.value("alias").toString());
        emit devicesChanged();
        return;
    }
    readyController(device, true);
    // its LEDs (and knob rings) are all sent again on the next tick: the
    // mappings of that device and those of any MIDI device
    resendLeds(deviceKey);
}

int ControlMapper::universeOf(const QString &deviceKey) const
{
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    for (quint32 u = 0; u < io->universesCount(); u++)
    {
        InputPatch *patch = io->inputPatch(u);
        if (patch != nullptr && patch->isPatched() && patch->pluginName() + "|" + patch->inputName() == deviceKey)
            return int(u);
    }
    return -1;
}

QString ControlMapper::deviceKeyOf(quint32 universe, QString *kind) const
{
    InputPatch *patch = m_core->doc()->inputOutputMap()->inputPatch(universe);
    if (patch == nullptr || patch->isPatched() == false)
        return QString();
    if (kind)
        *kind = kindOfPlugin(patch->pluginName());
    return patch->pluginName() + "|" + patch->inputName();
}

namespace
{

/** (Parte 2 · 6, w6fix) The input ($input) and the LEDs the show asked for on
 *  $universe and didn't get, other than the device $key: that one only took
 *  their number (InputOutputMap::unmatchedPatches()). Turning $key off keeps
 *  them: Save writes the controller of the show as it had it («la salida que
 *  tenía», D8), never «None» */
QList<Universe::RequestedPatch> requestsBesides(InputOutputMap *io, quint32 universe, const QString &key, bool input)
{
    QList<Universe::RequestedPatch> kept;
    Universe *uni = io->universe(universe);
    if (uni == nullptr)
        return kept;
    bool inputKept = false;
    for (const Universe::RequestedPatch &request : uni->requestedPatches())
    {
        const bool role = request.role == Universe::RequestedPatch::Feedback ||
                          (input && request.role == Universe::RequestedPatch::Input);
        if (role && request.plugin + '|' + request.name != key)
        {
            kept.append(request);
            inputKept = inputKept || request.role == Universe::RequestedPatch::Input;
        }
    }
    // (the device turned off is the show's own controller, found: its LEDs
    // asked for elsewhere go with it)
    if (input && inputKept == false)
        kept.clear();
    return kept;
}

void keepRequests(InputOutputMap *io, quint32 universe, const QList<Universe::RequestedPatch> &kept)
{
    Universe *uni = io->universe(universe);
    if (uni == nullptr)
        return;
    for (const Universe::RequestedPatch &request : kept)
        uni->setRequestedPatch(request);
}

} // namespace

void ControlMapper::setDeviceEnabled(const QString &key, bool enabled)
{
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    QString plugin = key.section('|', 0, 0);
    QString name = key.section('|', 1);
    int current = universeOf(key);
    // the input and feedback patches are saved in the show: it has to be saved
    // again, or opening it brings the device back as it was
    bool changed = false;

    if (enabled == false)
    {
        if (current >= 0)
        {
            // its LEDs go off while it can still hear us
            lightsOff(key);
            // (w6fix: the controller the show asked for there, when this one
            // only took its number, stays asked for)
            const QList<Universe::RequestedPatch> kept = requestsBesides(io, quint32(current), key, true);
            io->setInputPatch(quint32(current), KInputNone, QString(), QString(), QLCIOPlugin::invalidLine());
            io->setOutputPatch(quint32(current), KOutputNone, QString(), QString(), QLCIOPlugin::invalidLine(), true);
            keepRequests(io, quint32(current), kept);
            changed = true;
        }
    }
    else if (current < 0)
    {
        changed = true;
        // the first universe without an input; one more if they are all taken
        int universe = -1;
        for (quint32 u = 0; u < io->universesCount() && universe < 0; u++)
        {
            InputPatch *patch = io->inputPatch(u);
            if (patch == nullptr || patch->isPatched() == false)
                universe = int(u);
        }
        if (universe < 0)
        {
            io->addUniverse();
            io->startUniverses();
            universe = int(io->universesCount()) - 1;
        }

        int line = io->pluginInputs(plugin).indexOf(name);
        io->setInputPatch(quint32(universe), plugin, QString(), name, quint32(qMax(0, line)));
        // MIDI: every channel, with the MIDI channel in the input channel
        InputPatch *input = io->inputPatch(quint32(universe));
        if (input != nullptr && kindOfPlugin(plugin) == "midi")
            input->setPluginParameter("midichannel", MIDI_OMNI);
        // the LEDs, when the device can show them
        bool leds = io->pluginOutputs(plugin).contains(name);
        // (Parte 2 · 4, D4: a controller whose port isn't there, there under
        // the name Windows gives a second one: it takes that port at once,
        // and its LEDs too)
        if (leds == false && input != nullptr && input->lineGone() && kindOfPlugin(plugin) == "midi")
        {
            lookForAliases(plugin);
            const QString alias = input->lineAlias();
            leds = alias.isEmpty() == false && io->pluginOutputs(plugin).contains(alias);
        }
        if (leds)
            setDeviceFeedback(key, true);
        // (Parte 2 · 6, w6fix: a device enabled by hand there: what the show
        // asked for there and didn't get goes, its LEDs too)
        if (Universe *uni = io->universe(quint32(universe)))
        {
            uni->clearRequestedPatch(Universe::RequestedPatch::Input, 0);
            uni->clearRequestedPatch(Universe::RequestedPatch::Feedback, 0);
        }
    }

    io->saveDefaults();
    if (changed)
        m_core->doc()->setModified();
    // (Parte 2 · 4: what it is now, without telling it)
    rebuildPresence();
    emit devicesChanged();
}

void ControlMapper::setDeviceFeedback(const QString &key, bool enabled)
{
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    int universe = universeOf(key);
    if (universe < 0)
    {
        // (not enabled: its universe was removed, say) the switch shows it again
        emit devicesChanged();
        return;
    }

    QString plugin = key.section('|', 0, 0);
    QString name = key.section('|', 1);
    // the feedback as it was: the show changes only when it does
    auto feedback = [io, universe]() {
        OutputPatch *patch = io->feedbackPatch(quint32(universe));
        if (patch == nullptr || patch->output() == QLCIOPlugin::invalidLine())
            return QString();
        return QString("%1|%2").arg(patch->pluginName()).arg(patch->output());
    };
    const QString before = feedback();
    if (enabled)
    {
        const QStringList outputs = io->pluginOutputs(plugin);
        int line = outputs.indexOf(name);
        if (line < 0 && kindOfPlugin(plugin) == "osc")
            line = 0;
        // (Parte 2 · 4: a MIDI controller whose port isn't there, of a plugin
        // that finds its lines by name: its LEDs wait for it by its name, and
        // the show saves them; on the port of another name it uses as its
        // own (D4), they are there. Never at a number another device has)
        QLCIOPlugin *found = m_core->doc()->ioPluginCache()->plugin(plugin);
        const bool waited = line < 0 && kindOfPlugin(plugin) == "midi" && found != nullptr &&
                            found->property(KPluginLinesByName).toBool();
        if (line < 0 && waited == false)
        {
            emit devicesChanged();
            return;
        }
        if (waited)
        {
            io->setOutputPatch(quint32(universe), plugin, QString(), name, 0, true);
            InputPatch *input = io->inputPatch(quint32(universe));
            const QString alias = input != nullptr ? input->lineAlias() : QString();
            OutputPatch *leds = io->feedbackPatch(quint32(universe));
            if (leds != nullptr && leds->lineGone() && alias.isEmpty() == false && outputs.contains(alias))
            {
                leds->setLineAlias(alias);
                leds->reconnect();
            }
        }
        else
        {
            io->setOutputPatch(quint32(universe), plugin, QString(), outputs.value(line), quint32(line), true);
        }
        if (OutputPatch *patch = io->feedbackPatch(quint32(universe)))
            if (kindOfPlugin(plugin) == "midi")
                patch->setPluginParameter("midichannel", MIDI_OMNI);
        // a known controller gets its LEDs ready
        initControllers();
    }
    else
    {
        // its LEDs go off while it can still hear us
        lightsOff(key);
        // (Parte 2 · 6, w6fix: the LEDs the show asked for there, when this
        // device's only took their number, stay asked for)
        const QList<Universe::RequestedPatch> kept = requestsBesides(io, quint32(universe), key, false);
        io->setOutputPatch(quint32(universe), KOutputNone, QString(), QString(), QLCIOPlugin::invalidLine(), true);
        keepRequests(io, quint32(universe), kept);
    }
    m_sentFeedback.clear();
    io->saveDefaults();
    // (saved in the show, as the input)
    if (feedback() != before)
        m_core->doc()->setModified();
    // (Parte 2 · 4: what it is now, without telling it)
    rebuildPresence();
    emit devicesChanged();
}

void ControlMapper::setDeviceClock(const QString &key, bool enabled)
{
    const int universe = universeOf(key);
    OutputPatch *feedback = universe >= 0 ? m_core->doc()->inputOutputMap()->feedbackPatch(quint32(universe)) : nullptr;
    if (feedback != nullptr && feedback->isPatched() && kindOfPlugin(key.section('|', 0, 0)) == "midi")
    {
        feedback->setPluginParameter(KParameterClock, enabled);
        m_core->doc()->setModified();
    }
    emit devicesChanged();
}

void ControlMapper::updateClockOut()
{
    // (closing: it goes before the universes)
    if (m_core->tempo() == nullptr)
        return;
    QHash<quint32, QObject *> targets;
    for (const QVariantMap &device : enabledDevices())
    {
        const quint32 universe = device.value("universe").toUInt();
        // (one that isn't there: its Start when it comes back)
        if (device.value("clock").toBool() && device.value("waiting").toBool() == false &&
            device.value("ledsWaiting").toBool() == false)
            targets.insert(universe, m_core->doc()->inputOutputMap()->feedbackPatch(universe)->plugin());
    }
    m_core->tempo()->sendClockTo(targets);
}

void ControlMapper::setOscPorts(const QString &key, const QVariantMap &ports)
{
    const int universe = universeOf(key);
    if (universe < 0 || kindOfPlugin(key.section('|', 0, 0)) != "osc")
        return;
    InputPatch *input = m_core->doc()->inputOutputMap()->inputPatch(quint32(universe));
    OutputPatch *feedback = m_core->doc()->inputOutputMap()->feedbackPatch(quint32(universe));
    for (const char *name : { "inputPort", "feedbackIP", "feedbackPort" })
    {
        QVariant value = ports.value(name);
        if (value.isValid() == false)
            continue;
        if (QLatin1String(name) == QLatin1String("feedbackIP"))
        {
            const QHostAddress address(value.toString().trimmed());
            if (address.protocol() != QAbstractSocket::IPv4Protocol)
            {
                emit message(tr("“%1” isn't an IP address").arg(value.toString()));
                continue;
            }
            value = address.toString();
        }
        else if (value.toInt() < 1 || value.toInt() > 65535)
        {
            continue;
        }
        // (all in the input: turning the feedback off and on keeps them)
        input->setPluginParameter(name, value);
        if (QLatin1String(name) != QLatin1String("inputPort") && feedback != nullptr && feedback->isPatched())
            feedback->setPluginParameter(name, value);
    }
    // (all the values again, to where it goes now)
    m_sentFeedback.clear();
    m_core->doc()->setModified();
    emit devicesChanged();
}

void ControlMapper::slotUniversesChanged()
{
    // (a show loading: once, when it is loaded)
    if (m_core->doc()->isClearingOrLoading() == false)
        emit devicesChanged();
}

bool ControlMapper::refreshDevices()
{
    return lookAgain(true);
}

bool ControlMapper::lookAgain(bool tell)
{
    // Parte 2 · 4: the MIDI ports really looked at again first (one that came
    // is found, one there that didn't open is tried again, the others stay
    // open; every number fresh: a port that came before a controller gave it
    // another one's number). The controllers there and open before and
    // after it (not one that just came back: it got ready already)
    QSet<QString> before;
    for (const QVariantMap &device : enabledDevices())
    {
        if (device.value("kind").toString() == QLatin1String("midi") && statusOf(device) == QLatin1String("ok"))
            before.insert(device.value("key").toString());
    }
    bool changed = false;
    if (m_core->io() != nullptr && m_core->io()->midiWatcher() != nullptr)
        changed = m_core->io()->midiWatcher()->checkNow(true);
    // then their ports closed and opened again (a handle that died while its
    // name stayed: a sleep, a hub that lost power; a names-only look never
    // sees it) and, as when they come back, their mode and all their LEDs:
    // a controller that lost its power lost them too
    QList<QVariantMap> reopened;
    for (const QVariantMap &device : enabledDevices())
    {
        if (before.contains(device.value("key").toString()) && statusOf(device) == QLatin1String("ok"))
        {
            reopenPorts(device);
            reopened.append(device);
        }
    }
    for (const QVariantMap &device : enabledDevices())
    {
        const QString key = device.value("key").toString();
        bool was = false;
        for (const QVariantMap &r : std::as_const(reopened))
            was = was || r.value("key").toString() == key;
        if (was == false)
            continue;
        // (one that didn't open again: said, as any port that doesn't open)
        if (statusOf(device) != QLatin1String("ok"))
            transition(device, device.value("alias").toString());
        else
            readyAgain(device);
    }
    // (the changes speak for themselves: gone, back, a new controller)
    if (changed == false && tell)
        emit message(tr("Devices searched again"), false);
    emit devicesChanged();
    return changed;
}

void ControlMapper::afterResume()
{
    // (Windows lists the USB devices again: the watcher looks at once; the
    // controllers whose ports stayed listed are opened again a moment later,
    // their handles may have died with the sleep)
    QTimer::singleShot(m_resumeLookMs, this, [this]() {
        qCInfo(lcDtc) << "back from sleep: the MIDI controllers opened again";
        lookAgain(false);
    });
}

void ControlMapper::slotPortsRetried()
{
    // (what changed is said: a controller there that didn't open, open now)
    bool any = false;
    for (const QVariantMap &device : enabledDevices())
    {
        if (device.value("kind").toString() != QLatin1String("midi"))
            continue;
        const QString key = device.value("key").toString();
        const QString was = m_presence.value(key).status;
        transition(device, device.value("alias").toString());
        any = any || m_presence.value(key).status != was;
    }
    if (any)
        emit devicesChanged();
}

void ControlMapper::setResumeLookMsForTests(int ms)
{
    m_resumeLookMs = ms;
}

void ControlMapper::readyAgain(const QVariantMap &device)
{
    const QString key = device.value("key").toString();
    if (isReadyController(device))
        readyController(device, true);
    resendLeds(key);
    QTimer::singleShot(m_ledResendMs, this, [this, key]() {
        if (m_presence.value(key).status == QLatin1String("ok"))
            resendLeds(key);
    });
}

static void targetLeds(QVariantMap &props, const QString &target);
static bool isDimmedPad(const QVariantMap &props);

bool ControlMapper::reassignDevice(const QString &oldKey, const QString &newKey)
{
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    const int universe = universeOf(oldKey);
    const QString plugin = newKey.section('|', 0, 0);
    const QString name = newKey.section('|', 1);
    // (a device of its kind, there, that does nothing here)
    if (universe < 0 || newKey == oldKey || name.isEmpty() ||
        (universeOf(newKey) >= 0 && mappedDevices().value(newKey) > 0) ||
        kindOfPlugin(plugin) != kindOfPlugin(oldKey.section('|', 0, 0)))
        return false;
    const int line = int(io->pluginInputs(plugin).indexOf(name));
    if (line < 0)
        return false;
    bool newLeds = false;
    for (const QVariantMap &device : enabledDevices())
    {
        if (device.value("alias").toString() == name && device.value("plugin").toString() == plugin)
            return false;
        if (device.value("key").toString() == newKey)
            newLeds = device.value("feedback").toBool();
    }
    // (what it holds: its release won't come)
    releaseHeld(oldKey);
    setDeviceEnabled(newKey, false);

    // its universe, input and LEDs, to the other device, with their settings
    // (its MIDI channel...)
    InputPatch *input = io->inputPatch(quint32(universe));
    const QMap<QString, QVariant> inputParameters = input != nullptr ? input->getPluginParameters()
                                                                     : QMap<QString, QVariant>();
    OutputPatch *feedback = io->feedbackPatch(quint32(universe));
    const bool leds = feedback != nullptr && feedback->isPatched();
    const QMap<QString, QVariant> ledParameters = leds ? feedback->getPluginParameters() : QMap<QString, QVariant>();
    lightsOff(oldKey);
    io->setInputPatch(quint32(universe), plugin, QString(), name, quint32(line));
    if (InputPatch *now = io->inputPatch(quint32(universe)))
    {
        for (auto it = inputParameters.constBegin(); it != inputParameters.constEnd(); ++it)
            now->setPluginParameter(it.key(), it.value());
    }
    const int output = int(io->pluginOutputs(plugin).indexOf(name));
    if (leds && output >= 0)
    {
        io->setOutputPatch(quint32(universe), plugin, QString(), name, quint32(output), true);
        if (OutputPatch *now = io->feedbackPatch(quint32(universe)))
        {
            for (auto it = ledParameters.constBegin(); it != ledParameters.constEnd(); ++it)
                now->setPluginParameter(it.key(), it.value());
        }
    }
    else if (leds)
    {
        io->setOutputPatch(quint32(universe), KOutputNone, QString(), QString(), QLCIOPlugin::invalidLine(), true);
    }
    // (a choice by hand: what the show asked for there goes)
    if (Universe *uni = io->universe(quint32(universe)))
    {
        uni->clearRequestedPatch(Universe::RequestedPatch::Input, 0);
        uni->clearRequestedPatch(Universe::RequestedPatch::Feedback, 0);
    }
    // (the LEDs of the new one were on)
    if (newLeds && leds == false)
        setDeviceFeedback(newKey, true);

    // every mapping of it, to the other device
    int moved = 0;
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("device").toString() != oldKey)
            continue;
        m.insert("device", newKey);
        // (a known controller of another kind: its LEDs light in its own ways.
        // An RGB pad keeps the colours it has, the palette is the same; on the
        // APC mini mk2 and the SMC-PAD the ways are too)
        const QString target = m.value("target").toString();
        const QVariantMap known = controllerDefaults(m.value("source").toString(), newKey, m.value("channel").toUInt(),
                                                     isButton(target));
        if (known.isEmpty() == false && known.value("controller") != m.value("controller"))
        {
            const QVariantMap before = m;
            m.insert("controller", known.value("controller"));
            if (known.contains("onValue") && (isDimmedPad(before) == false || isDimmedPad(m) == false))
            {
                m.insert(known);
                m.insert("fadeValue", -1);
                m.insert("fadeChannel", 0);
                targetLeds(m, target);
                if (isRgbPad(before) && isRgbPad(m))
                {
                    m.insert("onValue", before.value("onValue"));
                    m.insert("pausedValue", before.value("pausedValue"));
                }
                settleLink(m, true);
            }
        }
        const int id = m.value("id").toInt();
        m_sentFeedback.remove(id);
        m_applied.remove(id);
        m_physical.remove(id);
        m_touch.remove(id);
        m_animatedLed.remove(id);
        moved++;
    }
    m_gone.remove(oldKey);
    m_presence.remove(oldKey);
    io->saveDefaults();
    m_core->doc()->setModified();
    const QString oldName = oldKey.section('|', 1);
    qCInfo(lcDtc).noquote() << "controller" << oldName << "replaced by" << name << QString("(U%1),").arg(universe + 1)
                            << moved << "mapping(s) moved";
    // (it gets ready, its LEDs are all sent)
    initControllers();
    emit mappingsChanged();
    emit devicesChanged();
    emit message(tr("The mappings of %1 go to %2").arg(oldName, name), false);
    return true;
}

int ControlMapper::adoptRenamedDevices()
{
    // Parte 2 · 4: a controller the show found by its UID on a port whose
    // name changed (a driver that names it anew, the same USB port): its
    // universe takes the new name (the engine's rule), so its mappings,
    // which name the old one, go with it: else nothing it does would work,
    // while its row says it is there
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    const QMap<quint32, QString> renames = io->takeInputRenames();
    int adopted = 0;
    for (auto it = renames.cbegin(); it != renames.cend(); ++it)
    {
        InputPatch *patch = io->inputPatch(it.key());
        const QString newKey = deviceKeyOf(it.key());
        if (patch == nullptr || newKey.isEmpty())
            continue;
        const QString oldKey = patch->pluginName() + "|" + it.value();
        if (oldKey == newKey || universeOf(oldKey) >= 0)
            continue;
        int moved = 0;
        for (QVariantMap &m : m_mappings)
        {
            if (m.value("device").toString() != oldKey)
                continue;
            m.insert("device", newKey);
            const int id = m.value("id").toInt();
            m_sentFeedback.remove(id);
            m_applied.remove(id);
            m_physical.remove(id);
            m_touch.remove(id);
            m_animatedLed.remove(id);
            moved++;
        }
        if (moved == 0)
            continue;
        adopted++;
        const QString newName = newKey.section('|', 1);
        qCInfo(lcDtc).noquote() << "controller" << it.value() << "found as" << newName
                                << QString("(U%1),").arg(it.key() + 1) << moved << "mapping(s) moved";
        emit message(tr("The mappings of %1 go to %2").arg(it.value(), newName), false);
    }
    if (adopted > 0)
        emit mappingsChanged();
    return adopted;
}

QVariantList ControlMapper::reassignCandidates(const QString &key) const
{
    QVariantList list;
    const QString kind = kindOfPlugin(key.section('|', 0, 0));
    const QHash<QString, int> mapped = mappedDevices();
    for (const QVariant &v : devices())
    {
        const QVariantMap device = v.toMap();
        if (device.value("kind").toString() != kind ||
            (device.value("enabled").toBool() && mapped.value(device.value("key").toString()) > 0) ||
            device.value("waiting").toBool() || device.value("key").toString() == key)
            continue;
        list.append(device);
    }
    return list;
}

void ControlMapper::tellWaitingDevices()
{
    // (with «Revisar el montaje al abrir» on, its notice lists the
    // controllers with mappings: here, only those without any, a MIDI input
    // that only brings a timecode, say: nothing else would say them)
    const bool checked = m_core->settings() != nullptr && m_core->settings()->checkOnOpen();
    const QHash<QString, int> mapped = checked ? mappedDevices() : QHash<QString, int>();
    QStringList names;
    for (const QVariantMap &device : enabledDevices())
    {
        if (device.value("kind").toString() == QLatin1String("midi") && device.value("waiting").toBool() &&
            (checked == false || mapped.value(device.value("key").toString()) <= 0))
            names.append(device.value("name").toString());
    }
    if (names.isEmpty())
        return;
    QStringList lines;
    for (int i = 0; i < qMin(3, int(names.size())); i++)
        lines.append(tr("%1 is not connected: its mappings will work once it is plugged in").arg(names.at(i)));
    if (names.size() > 3)
        lines.append(tr("and %n more", "", int(names.size()) - 3));
    qCInfo(lcDtc).noquote() << "show opened without its controller(s):" << names.join(", ");
    emit message(lines.join('\n'), false);
}

void ControlMapper::setLedResendMsForTests(int ms)
{
    m_ledResendMs = ms;
}

/*********************************************************************
 * Parte 2 · 4: controllers that come and go
 *********************************************************************/

void ControlMapper::rebuildPresence()
{
    QHash<QString, Presence> presence;
    m_gone.clear();
    for (const QVariantMap &device : enabledDevices())
    {
        const QString key = device.value("key").toString();
        Presence p = m_presence.value(key);
        const QString status = statusOf(device);
        if (p.status != status)
        {
            p.status = status;
            p.since = -1;
        }
        p.alias = device.value("alias").toString();
        presence.insert(key, p);
        // (only a MIDI controller: it is told when it comes back, transition().
        // A network or DMX USB input that waits takes no value while its
        // patch waits, and nothing would ever take it out of here)
        if (status == QLatin1String("gone") && device.value("kind").toString() == QLatin1String("midi"))
            m_gone.insert(key);
    }
    m_presence = presence;
    // (the ports of the MIDI plugins now: a port that comes later is new)
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    for (const QString &plugin : io->inputPluginNames())
    {
        if (kindOfPlugin(plugin) == QLatin1String("midi"))
            m_midiInputs.insert(plugin, io->pluginInputs(plugin));
    }
}

void ControlMapper::slotPluginConfigurationChanged(const QString &pluginName)
{
    QLCIOPlugin *plugin = m_core->doc()->ioPluginCache()->plugin(pluginName);
    if (kindOfPlugin(pluginName) != QLatin1String("midi") || plugin == nullptr || m_core->doc()->isClearingOrLoading())
    {
        // (never a device of another kind held as gone: its values come as
        // soon as its patch is back)
        for (auto it = m_gone.begin(); it != m_gone.end();)
        {
            if (it->section('|', 0, 0) == pluginName && kindOfPlugin(pluginName) != QLatin1String("midi"))
                it = m_gone.erase(it);
            else
                ++it;
        }
        emit devicesChanged();
        return;
    }
    // (a MIDI plugin lists its ports cheaply: no network card is read)
    const bool known = m_midiInputs.contains(pluginName);
    const QStringList before = m_midiInputs.value(pluginName);
    const QStringList now = plugin->inputs();
    m_midiInputs.insert(pluginName, now);

    // (D4) a controller that waits, back under the name Windows gives a
    // second one: it takes that port
    const QHash<QString, QString> aliased = lookForAliases(pluginName);

    const QList<QVariantMap> devices = enabledDevices();
    QSet<QString> enabled;
    for (const QVariantMap &device : devices)
    {
        enabled.insert(device.value("key").toString());
        // (back on the port it took as its own before, at once: said so too)
        if (device.value("plugin").toString() == pluginName)
            transition(device, aliased.value(device.value("key").toString(), device.value("alias").toString()));
    }
    // (devices turned off meanwhile)
    for (auto it = m_presence.begin(); it != m_presence.end();)
    {
        if (enabled.contains(it.key()) == false)
        {
            m_gone.remove(it.key());
            it = m_presence.erase(it);
        }
        else
        {
            ++it;
        }
    }

    // D3: a port plugged in that the show doesn't use: offered when it is a
    // known controller or its mappings name it (never the port a waiting
    // controller takes, nor one of a plugin seen for the first time)
    if (known)
    {
        QHash<QString, int> left;
        for (const QString &port : before)
            left[port]++;
        const QHash<QString, int> mapped = mappedDevices();
        for (const QString &port : now)
        {
            if (left.value(port) > 0)
            {
                left[port]--;
                continue;
            }
            const QString key = pluginName + "|" + port;
            if (enabled.contains(key) || isAliasPort(pluginName, port, devices))
                continue;
            if (controllerOf(port).isEmpty() == false || mapped.value(key) > 0)
            {
                qCInfo(lcDtc).noquote() << "new MIDI controller plugged in:" << port;
                emit newController(key, port);
            }
        }
    }
    emit devicesChanged();
}

void ControlMapper::transition(const QVariantMap &device, const QString &alias)
{
    const QString key = device.value("key").toString();
    const QString name = device.value("name").toString();
    const QString now = statusOf(device);
    const QString nowAlias = device.value("alias").toString();
    const QString where = QStringLiteral("(U%1)").arg(device.value("universe").toInt() + 1);
    auto it = m_presence.find(key);
    if (it == m_presence.end())
    {
        Presence p;
        p.status = now;
        p.alias = nowAlias;
        m_presence.insert(key, p);
        if (now == QLatin1String("gone") && device.value("kind").toString() == QLatin1String("midi"))
            m_gone.insert(key);
        return;
    }
    // (only a change is told: a port still held when it is tried again says
    // nothing more)
    const QString was = it->status;
    const QString wasAlias = it->alias;
    it->alias = nowAlias;
    // (there all along, but on another port: from the port of another name
    // it used as its own to its own one, or the other way, in one look: a
    // second identical controller plugged into its port, a fast re-seat.
    // Another device: ready as one that comes back)
    const bool switched = now == QLatin1String("ok") && was == now && nowAlias != wasAlias;
    if (now == was && switched == false)
        return;
    if (switched)
    {
        // (what the port it left held is let go of; nothing else to say of
        // it: it stays «ok»)
        const int released = releaseHeld(key);
        readyAgain(device);
        resetPickup(key);
        qCInfo(lcDtc).noquote() << "controller on another port:" << name << where
                                << (nowAlias.isEmpty() ? QStringLiteral("(its own)") : QStringLiteral("as \"%1\"").arg(nowAlias));
        QString text;
        if (nowAlias.isEmpty() == false)
            text = tr("%1 connected as «%2»").arg(name, nowAlias);
        else if (isReadyController(device))
            text = tr("%1 connected again: its mode and its LEDs, ready").arg(name);
        else
            text = tr("%1 connected again").arg(name);
        emit controllerChanged(name, nowAlias.isEmpty() ? QStringLiteral("back") : QStringLiteral("alias"), released,
                               key, text);
        return;
    }
    it->status = now;
    it->since = QDateTime::currentMSecsSinceEpoch();

    if (now == QLatin1String("gone"))
    {
        // unplugged: what it held is let go of (a flash, a fire of a special
        // effect, a hold of the show stop), as when a phone drops; nothing
        // goes to it; its LEDs are all sent when it comes back
        m_gone.insert(key);
        const int released = releaseHeld(key);
        for (const QVariantMap &m : std::as_const(m_mappings))
        {
            if (m.value("device").toString() != key)
                continue;
            const int id = m.value("id").toInt();
            m_sentFeedback.remove(id);
            m_touch.remove(id);
            m_animatedLed.remove(id);
        }
        qCWarning(lcDtc).noquote() << "controller disconnected:" << name << where
                                   << (released > 0 ? QStringLiteral("- %1 held button(s) let go of").arg(released) : QString());
        const QString text = released > 0
                ? tr("%1 was disconnected. What it held was let go of; its mappings come back by themselves when it is plugged in again.").arg(name)
                : tr("%1 was disconnected. Its mappings come back by themselves when it is plugged in again.").arg(name);
        emit controllerChanged(name, QStringLiteral("gone"), released, key, text);
        return;
    }
    if (was == QLatin1String("gone"))
    {
        // (its faders meet their targets again: one moved while it was away
        // jumps nothing)
        m_gone.remove(key);
        resetPickup(key);
    }
    if (now == QLatin1String("failed"))
    {
        // there and it doesn't open (another program holds it): its input
        // dead, what it held is let go of; said once
        int released = 0;
        if (device.value("reason").toString() == QLatin1String("input") && was != QLatin1String("gone"))
            released = releaseHeld(key);
        qCWarning(lcDtc).noquote() << "controller there but not opening:" << name << where
                                   << (device.value("reason").toString() == QLatin1String("leds") ? "(its LEDs)" : "(its input)");
        emit controllerChanged(name, QStringLiteral("busy"), released, key,
                               tr("%1 is connected but doesn't open (is another program using it?)").arg(name));
        return;
    }
    if (now == QLatin1String("ledsWaiting"))
    {
        // (it works; its LEDs wait for their port: all sent when it comes)
        for (const QVariantMap &m : std::as_const(m_mappings))
        {
            if (m.value("device").toString() == key)
                m_sentFeedback.remove(m.value("id").toInt());
        }
        qCInfo(lcDtc).noquote() << "controller input back, its LEDs waiting:" << name << where;
        return;
    }

    // back: its mode (as «Get ready»), all its LEDs on the next tick and once
    // more a moment later (a controller still starting may miss the first)
    const bool ready = isReadyController(device);
    readyAgain(device);
    resetPickup(key);
    QString text;
    if (alias.isEmpty() == false)
        text = tr("%1 connected as «%2»").arg(name, alias);
    else if (ready)
        text = tr("%1 connected again: its mode and its LEDs, ready").arg(name);
    else
        text = tr("%1 connected again").arg(name);
    qCInfo(lcDtc).noquote() << "controller connected again:" << name << where
                            << (alias.isEmpty() ? QString() : QStringLiteral("as \"%1\"").arg(alias));
    emit controllerChanged(name, alias.isEmpty() ? QStringLiteral("back") : QStringLiteral("alias"), 0, key, text);
}

int ControlMapper::releaseHeld(const QString &key)
{
    // its mappings and those on any device of its kind (a MIDI device: not
    // the keyboard, not OSC)
    const QString kind = kindOfPlugin(key.section('|', 0, 0));
    QList<int> held;
    for (const QVariantMap &m : std::as_const(m_mappings))
    {
        const QString device = m.value("device").toString();
        if (m.value("source").toString() != kind || (device.isEmpty() == false && device != key))
            continue;
        const int id = m.value("id").toInt();
        if (m_pressed.value(id, false))
            held.append(id);
    }
    int released = 0;
    for (int id : std::as_const(held))
    {
        for (QVariantMap &m : m_mappings)
        {
            if (m.value("id").toInt() != id)
                continue;
            // (a button: its release, as if the pad was let go of; an
            // incremental fader only forgets its press)
            if (isButton(m.value("target").toString()))
            {
                apply(m, 0);
                released++;
            }
            else
            {
                m_pressed.insert(id, false);
            }
            break;
        }
    }
    return released;
}

void ControlMapper::resendLeds(const QString &key)
{
    const QString kind = kindOfPlugin(key.section('|', 0, 0));
    for (const QVariantMap &m : std::as_const(m_mappings))
    {
        const QString device = m.value("device").toString();
        if (m.value("source").toString() == kind && (device == key || device.isEmpty()))
            m_sentFeedback.remove(m.value("id").toInt());
    }
}

void ControlMapper::resetPickup(const QString &key)
{
    const QString kind = kindOfPlugin(key.section('|', 0, 0));
    for (const QVariantMap &m : std::as_const(m_mappings))
    {
        const QString device = m.value("device").toString();
        if (m.value("source").toString() != kind || (device != key && device.isEmpty() == false))
            continue;
        const int id = m.value("id").toInt();
        m_applied.remove(id);
        m_physical.remove(id);
    }
}

bool ControlMapper::isAliasPort(const QString &plugin, const QString &port, const QList<QVariantMap> &devices) const
{
    for (const QVariantMap &device : devices)
    {
        if (device.value("plugin").toString() != plugin)
            continue;
        if (device.value("alias").toString() == port)
            return true;
        const QString name = device.value("name").toString();
        if (device.value("waiting").toBool() && name != port && withoutNumber(name) == withoutNumber(port))
            return true;
    }
    return false;
}

QHash<QString, QString> ControlMapper::lookForAliases(const QString &pluginName)
{
    QHash<QString, QString> made;
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    QLCIOPlugin *plugin = m_core->doc()->ioPluginCache()->plugin(pluginName);
    if (plugin == nullptr || kindOfPlugin(pluginName) != QLatin1String("midi") ||
        plugin->property(KPluginLinesByName).toBool() == false)
        return made;
    const QList<QVariantMap> devices = enabledDevices();
    // the ones that wait, by their name without the number of Windows (two
    // that wait for one name: which one? neither)
    QHash<QString, int> waiting;
    QSet<QString> used;
    for (const QVariantMap &device : devices)
    {
        if (device.value("plugin").toString() != pluginName)
            continue;
        used.insert(device.value("name").toString());
        if (device.value("alias").toString().isEmpty() == false)
            used.insert(device.value("alias").toString());
        if (device.value("waiting").toBool())
            waiting[withoutNumber(device.value("name").toString())]++;
    }
    if (waiting.isEmpty())
        return made;
    const QStringList inputs = plugin->inputs();
    const QStringList outputs = plugin->outputs();
    for (const QVariantMap &device : devices)
    {
        if (device.value("plugin").toString() != pluginName || device.value("waiting").toBool() == false)
            continue;
        const QString name = device.value("name").toString();
        const QString base = withoutNumber(name);
        if (waiting.value(base) != 1)
            continue;
        // the only port of that name, but for its number, nobody's
        QStringList candidates;
        for (const QString &port : inputs)
        {
            if (port != name && withoutNumber(port) == base && used.contains(port) == false)
                candidates.append(port);
        }
        if (candidates.size() != 1 || controllerOf(candidates.first()) != controllerOf(name))
            continue;
        const QString alias = candidates.first();
        const quint32 universe = device.value("universe").toUInt();
        InputPatch *input = io->inputPatch(universe);
        if (input == nullptr)
            continue;
        input->setLineAlias(alias);
        input->reconnect();
        if (input->lineAlias() != alias)
        {
            input->setLineAlias(QString());
            continue;
        }
        // (its LEDs too, when they wait for theirs)
        OutputPatch *leds = io->feedbackPatch(universe);
        if (leds != nullptr && leds->isPatched() && leds->lineGone() && outputs.contains(alias))
        {
            leds->setLineAlias(alias);
            leds->reconnect();
        }
        used.insert(alias);
        made.insert(device.value("key").toString(), alias);
        qCInfo(lcDtc).noquote() << "controller" << name << "came back as" << alias
                                << "- it takes that port (the show keeps its name)";
    }
    return made;
}

void ControlMapper::reopenPorts(const QVariantMap &device)
{
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    const quint32 universe = device.value("universe").toUInt();
    InputPatch *input = io->inputPatch(universe);
    if (input == nullptr || input->plugin() == nullptr || input->plugin()->property(KPluginKeepsOpenLines).toBool() == false)
        return;
    input->reopen();
    OutputPatch *leds = io->feedbackPatch(universe);
    if (leds != nullptr && leds->isPatched() && leds->plugin() == input->plugin())
        leds->reopen();
}

void ControlMapper::slotUniverseAboutToBeRemoved(int universe)
{
    // the device of that universe: its LEDs go off while it can still hear us
    const QString key = deviceKeyOf(quint32(universe));
    if (key.isEmpty())
        return;
    lightsOff(key);
    m_sentFeedback.clear();
}

/*********************************************************************
 * Targets
 *********************************************************************/

QVariantList ControlMapper::targets() const
{
    auto t = [](const QString &target, const QString &kind, const QString &name, const QString &needs) {
        QVariantMap map;
        map.insert("target", target);
        map.insert("kind", kind);
        map.insert("name", name);
        map.insert("needs", needs);
        return map;
    };
    return QVariantList()
        << t("scene", "button", tr("Play a scene"), "function")
        << t("sceneIndex", "button", tr("Scene N of a group"), "zoneIndex")
        << t("groupRelease", "button", tr("Release a group"), "zoneAll")
        << t("groupNext", "button", tr("Next scene of a group"), "zoneAll")
        << t("groupPrevious", "button", tr("Previous scene of a group"), "zoneAll")
        << t("blackout", "button", tr("Blackout"), "")
        << t("stopAll", "button", tr("Stop all"), "")
        // (the protected special effects: they only fire armed)
        << t("armEffects", "button", tr("Arm the special effects"), "")
        // (a safety light: held a second, as the Pause key)
        << t("showStop", "button", tr("Show stop (hold 1 s)"), "")
        // (Stop all undone, in its 10 s; a fade to black of its time, then
        // Blackout: pressed again during it, Blackout at once)
        << t("recoverStopped", "button", tr("Bring back what was playing"), "")
        << t("fadeToBlack", "button", tr("Fade to black"), "time")
        // (Parte 2 · 5: the health pilot, its LED; a press: «enterado»)
        << t("health", "button", tr("Live health"), "")
        << t("pauseAll", "button", tr("Pause all"), "")
        << t("dmxInput", "button", tr("DMX input"), "")
        << t("tap", "button", tr("Tap tempo"), "")
        << t("one", "button", tr("On the 1 (the FX at the BPM start again)"), "")
        << t("beatgo", "button", tr("BeatGO"), "")
        << t("pressGo", "button", tr("GO (scene buttons start and mark the rhythm)"), "")
        << t("pressStop", "button", tr("Stop (scene buttons stop)"), "")
        << t("palette", "button", tr("Palette"), "palette")
        << t("mixerFull", "button", tr("Mixer: full"), "mixer")
        << t("mixerBlackout", "button", tr("Mixer: blackout"), "mixer")
        << t("mixerFlash", "button", tr("Mixer: flash"), "mixer")
        << t("mixerFlashExclusive", "button", tr("Mixer: exclusive flash"), "mixer")
        << t("mixerFullExclusive", "button", tr("Mixer: exclusive full"), "mixer")
        << t("mixerStrobe", "button", tr("Mixer: strobe"), "mixer")
        << t("playbackGo", "button", tr("Playback: GO"), "playback")
        << t("playbackBack", "button", tr("Playback: back"), "playback")
        << t("playbackPauseBack", "button", tr("Playback: pause / back"), "playback")
        << t("playbackFlash", "button", tr("Playback: flash"), "playback")
        << t("playbackRelease", "button", tr("Playback: release"), "playback")
        << t("playbackSelect", "button", tr("Playback: select"), "playback")
        << t("playbackGoTo", "button", tr("Playback: go to a cue"), "playbackCue")
        << t("playbackMainGo", "button", tr("GO of the selected playback"), "")
        << t("playbackMainBack", "button", tr("Back of the selected playback"), "")
        << t("playbackPage", "button", tr("Playback page N"), "playbackPage")
        << t("playbackPageNext", "button", tr("Next playback page"), "")
        << t("playbackPagePrevious", "button", tr("Previous playback page"), "")
        << t("playbackReleaseAll", "button", tr("Release all playbacks"), "")
        // (barra de pestañas · ola 2: a page of the program, from a pad or a
        // key; never from the SHOW, the phone or a cue)
        << t("appPage", "button", tr("Go to a tab"), "appPage")
        // (ola 3: a page of the SHOW; also in the kiosk)
        << t("showPage", "button", tr("SHOW page"), "showPage")
        << t("showPageNext", "button", tr("Next SHOW page"), "")
        << t("showPagePrevious", "button", tr("Previous SHOW page"), "")
        // (to the video or another program)
        << t("sendOsc", "button", tr("Send OSC"), "message")
        << t("sendMidi", "button", tr("Send MIDI"), "message")
        // (bancos: only on a controller)
        << t("shift", "button", tr("Shift: held, the controls do something else"), "")
        << t("bankGroups", "button", tr("Bank: next 8 groups"), "")
        << t("bankScenes", "button", tr("Bank: next 8 scenes"), "")
        << t("grandMaster", "fader", tr("Grand master"), "")
        << t("groupMaster", "fader", tr("Master of a group"), "zone")
        << t("groupSpeed", "fader", tr("Live speed of a group"), "zone")
        << t("sceneDimmer", "fader", tr("Live dimmer of a scene"), "function")
        << t("sceneSpeed", "fader", tr("Live speed of a scene"), "function")
        << t("sceneSize", "fader", tr("Live size of a scene"), "function")
        << t("scenePhase", "fader", tr("Live phase of a scene"), "function")
        << t("bpm", "fader", tr("BPM"), "")
        << t("mixerDimmer", "fader", tr("Mixer: dimmer"), "mixer")
        << t("mixerHue", "fader", tr("Mixer: hue"), "mixer")
        << t("mixerSaturation", "fader", tr("Mixer: saturation"), "mixer")
        << t("mixerStrobeHz", "fader", tr("Mixer: strobe speed"), "mixer")
        << t("surfaceFader", "fader", tr("Fader of the SHOW"), "surface")
        << t("playbackFader", "fader", tr("Playback: fader"), "playback")
        << t("cueSpeed", "fader", tr("Cue speed (all cuelists)"), "")
        << t("playbackLiveTime", "fader", tr("Live time of a playback"), "playback")
        << t("playbackSelectedLiveTime", "fader", tr("Live time of the selected playback"), "");
}

bool ControlMapper::isButton(const QString &target) const
{
    // read for every mapping on every feedback tick: the kinds are kept
    if (m_buttonKinds.isEmpty())
    {
        for (const QVariant &v : targets())
        {
            const QVariantMap t = v.toMap();
            m_buttonKinds.insert(t.value("target").toString(), t.value("kind").toString() == "button");
        }
    }
    // (an unknown target is a button)
    return m_buttonKinds.value(target, true);
}

/** (Barra de pestañas · ola 2) The ids of pages(), in their order: those of
 *  pageTable in Main.qml */
static const QStringList &pageIds()
{
    static const QStringList ids = { "live", "show", "playbacks", "program", "scenes", "patch", "fixtures",
                                     "outputs", "mappings", "monitor", "plan", "options" };
    return ids;
}

QVariantList ControlMapper::pages(const QString &keep) const
{
    // (the names of the tabs, in the order of pageIds())
    const QStringList names = { tr("Live"), tr("Show"), tr("Playbacks"), tr("Program"), tr("Scenes"), tr("Patch"),
                                tr("Fixtures"), tr("Outputs"), tr("Mappings"), tr("Monitor"), tr("Plan"), tr("Options") };
    QVariantList list;
    for (int i = 0; i < pageIds().count(); i++)
        list.append(QVariantMap({ { "id", pageIds().at(i) }, { "name", names.value(i) } }));
    // (a mapping of a newer version: its tab, as it is)
    if (keep.isEmpty() == false && isPage(keep) == false)
        list.append(QVariantMap({ { "id", keep }, { "name", tr("%1 (not in this version)").arg(keep) } }));
    return list;
}

bool ControlMapper::isPage(const QString &id)
{
    return pageIds().contains(id);
}

bool ControlMapper::isShowPageTarget(const QString &target)
{
    return target == QLatin1String("showPage") || target == QLatin1String("showPageNext") ||
           target == QLatin1String("showPagePrevious");
}

QString ControlMapper::shownPage() const
{
    return m_shownPage;
}

void ControlMapper::setShownPage(const QString &id)
{
    // (the LEDs follow on the next tick of the feedback)
    if (id == m_shownPage)
        return;
    m_shownPage = id;
    emit shownPageChanged();
}

/** The popups open in $window, whatever they are, and the dialogs of the
 *  system (open, save) */
static QList<QObject *> openPopups(QObject *window)
{
    QList<QObject *> open;
    if (window == nullptr)
        return open;
    // (the objects of QML are children of what declared or made them: the
    // window, a page, a dialog, a menu, a Loader. The rows of a Repeater or
    // of a list have no parent object, only a parent on screen: their menus
    // and dialogs (the scenes of Directo, the strips of the playbacks) are
    // looked for from each row)
    QList<QObject *> roots { window };
    if (const QQuickWindow *quick = qobject_cast<QQuickWindow *>(window))
    {
        QList<QQuickItem *> next { quick->contentItem() };
        while (next.isEmpty() == false)
        {
            QQuickItem *item = next.takeLast();
            if (item == nullptr)
                continue;
            if (item->parent() == nullptr)
                roots.append(item);
            next.append(item->childItems());
        }
    }
    for (const QObject *root : std::as_const(roots))
    {
        const QList<QObject *> objects = root->findChildren<QObject *>();
        for (QObject *object : objects)
        {
            if ((object->inherits("QQuickPopup") == false && object->inherits("QQuickAbstractDialog") == false) ||
                object->property("visible").toBool() == false)
                continue;
            // (the ones of another window, declared in this one, are not in its way)
            const QQuickItem *on = object->property("parent").value<QQuickItem *>();
            if (on == nullptr || on->window() == nullptr || on->window() == window)
                open.append(object);
        }
    }
    return open;
}

/** A modal popup (a dialog, the password), a menu or a dialog of the system;
 *  never a tooltip, a drop-down list, the manual, the guide, the list of the
 *  health pilot or «Revisar» */
static bool isDialog(const QObject *popup)
{
    return popup->inherits("QQuickAbstractDialog") || popup->property("modal").toBool() || popup->inherits("QQuickMenu");
}

bool ControlMapper::dialogOpen(QObject *window)
{
    const QList<QObject *> open = openPopups(window);
    return std::any_of(open.cbegin(), open.cend(), isDialog);
}

bool ControlMapper::takeEsc(QObject *window)
{
    // the one on top: the last child of the overlay, as they open
    QObject *top = nullptr;
    int place = -1;
    const QList<QObject *> open = openPopups(window);
    for (QObject *popup : open)
    {
        const QObject *on = popup->property("parent").value<QObject *>();
        if (isDialog(popup) == false && (on == nullptr || on->inherits("QQuickComboBox") == false))
            continue;
        const QQuickItem *item = popup->property("contentItem").value<QQuickItem *>();
        while (item != nullptr && item->parentItem() != nullptr && item->parentItem()->inherits("QQuickOverlay") == false)
            item = item->parentItem();
        const int at = item == nullptr || item->parentItem() == nullptr ? 0 :
                       int(item->parentItem()->childItems().indexOf(const_cast<QQuickItem *>(item)));
        if (at >= place)
        {
            top = popup;
            place = at;
        }
    }
    if (top != nullptr)
    {
        const int KCloseOnEscape = 0x10; // (Popup.CloseOnEscape)
        return (top->property("closePolicy").toInt() & KCloseOnEscape) != 0 && QMetaObject::invokeMethod(top, "close");
    }

    QQuickItem *field = qobject_cast<QQuickItem *>(QGuiApplication::focusObject());
    if (field == nullptr || field->window() != window)
        return false;
    const bool lines = field->inherits("QQuickTextEdit");
    if (field->inherits("QQuickTextInput") == false && lines == false)
        return false;
    // (a SpinBox: the number it holds, its − and + changed it too)
    QQuickItem *box = field->parentItem();
    const bool spin = box != nullptr && (box->inherits("QQuickSpinBox") || box->inherits("QQuickDoubleSpinBox"));
    const QString now = field->property("text").toString();
    // (what was written in it by the page, the name of another scene or a line
    // emptied, stays: only what was typed goes back)
    const QString was = spin ? box->property("displayText").toString()
                             : (m_field == field && (lines || now == m_fieldTyped) ? m_fieldText : now);
    if (now == was)
        return false;
    // (a text of several lines stays as it is written: too much to lose)
    if (lines == false)
    {
        field->setProperty("text", was);
        if (spin == false)
            QMetaObject::invokeMethod(field, "textEdited");
    }
    QQuickItem *around = spin ? box->parentItem() : box;
    if (around != nullptr)
        around->forceActiveFocus();
    return true;
}

void ControlMapper::keepFieldText(QObject *field)
{
    if (m_field != nullptr)
        disconnect(m_field, nullptr, this, SLOT(slotFieldEdited()));
    m_field = field;
    m_fieldText = m_fieldTyped = field == nullptr ? QString() : field->property("text").toString();
    if (field != nullptr && field->inherits("QQuickTextInput"))
        connect(field, SIGNAL(textEdited()), this, SLOT(slotFieldEdited()));
}

void ControlMapper::slotFieldEdited()
{
    if (m_field != nullptr)
        m_fieldTyped = m_field->property("text").toString();
}

int ControlMapper::selectedSceneId() const
{
    return SELECTED_SCENE;
}

bool ControlMapper::usesSelectedScene() const
{
    for (const QVariantMap &m : m_mappings)
        if (onSelectedScene(m))
            return true;
    return false;
}

QVariantMap ControlMapper::defaultsFor(const QString &target) const
{
    QVariantMap m;
    m.insert("source", "midi");
    m.insert("device", QString());
    m.insert("channel", 0);
    m.insert("key", QString());
    m.insert("target", target);
    m.insert("functionId", -1);
    m.insert("zoneId", -1);
    m.insert("index", 0);
    m.insert("mixerId", -1);
    bool button = isButton(target);
    m.insert("mode", button ? (target == "mixerFlash" || target == "mixerFlashExclusive" ||
                               target == "playbackFlash" ? "flash" : "toggle")
                            : "absolute");
    m.insert("min", 0);
    m.insert("max", 100);
    m.insert("invert", false);
    m.insert("step", 5);
    m.insert("loop", false);
    m.insert("pickup", false);
    m.insert("feedback", true);
    m.insert("onValue", 127);
    m.insert("offValue", 0);
    m.insert("pausedValue", 64);
    // the MIDI channel of each state (0: the default of the state, see
    // defaultLedChannel): on some controllers (APC mini mk2, APC40 mkII) it
    // sets the brightness, the pulsing or the blinking
    m.insert("onChannel", 0);
    m.insert("offChannel", 0);
    m.insert("pausedChannel", 0);
    // a scene fading in or out: no colour of its own (-1), it shows on and
    // then off as always
    m.insert("fadeValue", -1);
    m.insert("fadeChannel", 0);
    // (Parte 2 · 5, w5pad: the health pad's fourth state, «Error visto»,
    // without a colour of its own (-1) takes that of «Error nuevo», whatever
    // it becomes: see ledValue. A copy of the 127 here would come back when
    // a show saved without one loads, in place of the on colour)
    m.insert("controller", QString());
    if (target == "palette")
    {
        // on its own fixtures (-1) or a fixture group
        m.insert("paletteId", -1);
        m.insert("groupId", -1);
    }
    // (its time, ms)
    if (target == "fadeToBlack")
        m.insert("time", SafetyManager::fadeToBlackDefaultMs());
    // (barra de pestañas · ola 2: no page yet, «Elige una pestaña…»)
    if (target == "appPage")
        m.insert("pageId", QString());
    // (ola 3: no page yet, «Elige una página…»)
    if (target == "showPage")
        m.insert("showPageId", QString());
    m.insert(MessageSender::defaults(target));
    if (target.startsWith("playback"))
    {
        // a slot of the current playback page (pbPage -1), the first cue;
        // "page" is the page of the SHOW
        m.insert("pbPage", target == "playbackPage" ? 0 : -1);
        m.insert("slot", 0);
        m.insert("cue", 0);
    }
    return m;
}

/*********************************************************************
 * Mappings
 *********************************************************************/

QVariantList ControlMapper::mappings() const
{
    QVariantList list;
    for (const QVariantMap &m : m_mappings)
    {
        QVariantMap item = m;
        item.insert("sourceText", describeSource(m));
        item.insert("targetText", describeTarget(m));
        const bool button = isButton(m.value("target").toString());
        item.insert("button", button);
        // (on Pause: it has the key, not the show stop; the list shows it)
        item.insert("pauseKey", onPauseKey(m));
        // (the colour its LED shows when on, and whether it is the colour of
        // a button of the SHOW or of a playback: the chip of the list)
        item.insert("ledRgb", button ? ledRgb(m) : QString());
        // (a link of a later version, which this one doesn't follow: as none)
        const QString ledFrom = m.value("ledFrom").toString();
        item.insert("ledLinked", ledFrom == QLatin1String("button") || ledFrom == QLatin1String("slot"));
        list.append(item);
    }
    return list;
}

int ControlMapper::revision() const
{
    return m_revision;
}

QHash<QString, int> ControlMapper::mappedDevices() const
{
    // (Parte 2 · 6) any device, and the keys of the keyboard: no device to miss
    QHash<QString, int> counts;
    for (const QVariantMap &m : m_mappings)
    {
        const QString device = m.value("device").toString();
        if (device.isEmpty() || m.value("source").toString() == QLatin1String("key"))
            continue;
        counts[device]++;
    }
    return counts;
}

bool ControlMapper::drivesNothing(const QVariantMap &m) const
{
    // (Parte 2 · 6) what describeTarget() names as gone
    const QString target = m.value("target").toString();
    const int functionId = m.value("functionId", -1).toInt();
    if (isSceneTarget(target))
    {
        // (-2: the selected scene)
        if (functionId == SELECTED_SCENE)
            return false;
        return functionId < 0 || m_core->doc()->function(quint32(functionId)) == nullptr;
    }
    if (target == QLatin1String("sceneIndex") || target == QLatin1String("groupMaster") ||
        target.startsWith(QLatin1String("group")))
    {
        const int zoneId = m.value("zoneId", ALL_GROUPS).toInt();
        if (zoneId == ALL_GROUPS)
            return target == QLatin1String("sceneIndex");
        return zoneId < 0 || m_core->zones() == nullptr || m_core->zones()->zoneById(quint32(zoneId)) == nullptr;
    }
    if (target == QLatin1String("palette"))
    {
        if (m_core->palettes() == nullptr || m_core->palettes()->palette(m.value("paletteId", -1).toInt()).isEmpty())
            return true;
        // (-1: its own fixtures; -2: a group deleted since)
        const int groupId = m.value("groupId", -1).toInt();
        return groupId < -1 || (groupId >= 0 && m_core->doc()->fixtureGroup(quint32(groupId)) == nullptr);
    }
    if (target.startsWith(QLatin1String("mixer")))
        return m_core->mixer() == nullptr || m_core->mixer()->hasMixer(m.value("mixerId", -1).toInt()) == false;
    if (target == QLatin1String("surfaceFader"))
        return m_core->surface() == nullptr || surfacePageOf(m) < 0;
    // (barra de pestañas · ola 2) no page chosen, or one this version
    // doesn't have (a show of a newer one)
    if (target == QLatin1String("appPage"))
        return isPage(m.value("pageId").toString()) == false;
    // (ola 3) no page chosen, or one deleted
    if (target == QLatin1String("showPage"))
        return m_core->surface() == nullptr || m_core->surface()->pageIndex(m.value("showPageId").toString()) < 0;
    if (isSlotTarget(target))
    {
        // a playback bound to its function: that one, deleted; a slot of a
        // page that went (-1), or a SHOW cuelist button without its cuelist
        if (isFunctionTarget(target) && functionId >= 0)
            return m_core->doc()->function(quint32(functionId)) == nullptr;
        return m.value("slot", -1).toInt() < 0 && target != QLatin1String("playbackPage");
    }
    return false;
}

QList<int> ControlMapper::deadMappings() const
{
    QList<int> ids;
    for (const QVariantMap &m : m_mappings)
    {
        if (drivesNothing(m))
            ids.append(m.value("id").toInt());
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

int ControlMapper::addMapping(const QVariantMap &mapping)
{
    QVariantMap m = defaultsFor(mapping.value("target", "scene").toString());
    for (auto it = mapping.cbegin(); it != mapping.cend(); ++it)
        m.insert(it.key(), it.value());
    normalizeMapping(m);
    m.insert("id", ++m_lastId);
    m_mappings.append(m);
    m_core->doc()->setModified();
    emit mappingsChanged();
    return m_lastId;
}

void ControlMapper::releaseMusic(int id)
{
    const QVariantMap m = mapping(id);
    if (m.value("source").toString() == QLatin1String("audio") && isButton(m.value("target").toString()) &&
        m_pressed.value(id, false))
        apply(m, 0);
}

void ControlMapper::updateMapping(int id, const QVariantMap &props)
{
    releaseMusic(id);
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("id").toInt() != id)
            continue;
        // (the colours of the SHOW: what the link of its LED follows)
        const QVariantMap before = m;
        // moved to another control or device, or no feedback any more: the old LED goes off
        for (const char *key : { "source", "device", "channel", "key", "feedback", "target", "shift" })
        {
            if (props.contains(key) && props.value(key) != m.value(key))
            {
                lightOff(m);
                m_sentFeedback.clear();
                break;
            }
        }
        // (Parte 2 · 5, w5pad: made the pad of the health pilot here)
        const bool becomesHealth = props.value("target").toString() == QLatin1String("health") &&
                                   m.value("target").toString() != QLatin1String("health");
        // a new target brings the modes of its kind
        if (props.contains("target") && isButton(props.value("target").toString()) != isButton(m.value("target").toString()))
            m.insert("mode", isButton(props.value("target").toString()) ? "toggle" : "absolute");
        if (props.contains("target") && props.value("target") != m.value("target"))
        {
            // and the keys only it has (pbPage, slot, cue...); a scene picked
            // for another target doesn't become the function of a playback
            const QString target = props.value("target").toString();
            const QString old = m.value("target").toString();
            const QVariantMap defaults = defaultsFor(target);
            for (auto it = defaults.cbegin(); it != defaults.cend(); ++it)
                if (m.contains(it.key()) == false)
                    m.insert(it.key(), it.value());
            if (target.startsWith("playback") && old.startsWith("playback") == false &&
                props.contains("functionId") == false)
                m.insert("functionId", -1);
            // pbPage is "page N" for a page button, the page of the slot (-1
            // the current one) for the others: it doesn't carry over between them
            if (target.startsWith("playback") && old.startsWith("playback") &&
                (target == "playbackPage") != (old == "playbackPage") && props.contains("pbPage") == false)
                m.insert("pbPage", defaults.value("pbPage"));
        }
        // another kind of control: a device of the old kind would never send it
        // (keys come from no device: one left there hides the key)
        if (props.contains("source") && props.contains("device") == false && props.value("source") != m.value("source"))
        {
            const QString source = props.value("source").toString();
            const QString device = m.value("device").toString();
            if (device.isEmpty() == false && (source == "key" || kindOfPlugin(device.section('|', 0, 0)) != source))
                m.insert("device", QString());
        }
        for (auto it = props.cbegin(); it != props.cend(); ++it)
            if (it.key() != "id")
                m.insert(it.key(), it.value());
        // (Parte 2 · 5, w5pad) an RGB pad that becomes the health pad keeps
        // its colours, but «Error nuevo» and «Error visto» light the pilot's
        // way again, blinking and solid (defaultLedChannel), unless given
        // here: how they lit for the old target (a scene's on full, its fades
        // pulsing) is not what they say now
        if (becomesHealth && isRgbPad(m))
        {
            for (const char *key : { "onChannel", "fadeChannel" })
                if (props.contains(key) == false)
                    m.insert(key, 0);
            // (w5pfix) «Aviso» keeps the way it lit, unless that is now the
            // way of «Error nuevo» or «Error visto» (the held blink of a show
            // stop pad, the solid of an arming one): then it pulses (10, on
            // both controllers), so the three never look the same
            if (props.contains("pausedChannel") == false)
            {
                auto look = [&m](const QString &state) {
                    int c = m.value(state + "Channel").toInt();
                    if (c == 0)
                        c = defaultLedChannel(m, state);
                    // (0 and 1, the channel of the control: the same)
                    return qMakePair(ledValue(m, state), qMax(1, c));
                };
                const QPair<int, int> paused = look("paused");
                const QPair<int, int> fresh = look("on");
                const QPair<int, int> seen = look("fade");
                const QPair<int, int> pulsing(paused.first, 10);
                if ((paused == fresh || paused == seen) && pulsing != fresh && pulsing != seen)
                    m.insert("pausedChannel", 10);
            }
        }
        // (the colours of the SHOW) a LED linked to a button or a playback
        // follows a new control, target or link. One that can't be linked
        // any more (not a colour pad, a pad of the safety) keeps its colours;
        // learnt again on a button of one LED of its controller, it takes
        // the LEDs of that button, and on another controller its off is dark
        if (m.value("ledFrom").toString().isEmpty() == false)
        {
            auto changedKey = [&before, &m](std::initializer_list<const char *> keys) {
                for (const char *key : keys)
                    if (before.value(key) != m.value(key))
                        return true;
                return false;
            };
            const bool control = changedKey({ "source", "device", "channel", "key", "controller" });
            const bool link = changedKey({ "ledFrom", "ledSection", "ledCell" });
            const bool drives = changedKey({ "target", "functionId", "zoneId", "paletteId", "groupId", "mixerId",
                                             "pbPage", "slot", "cue", "cueUid", "mode" });
            const QString from = m.value("ledFrom").toString();
            if ((from == QLatin1String("button") || from == QLatin1String("slot")) &&
                canLinkLeds(m, from) == false)
            {
                for (const char *key : { "ledFrom", "ledSection", "ledCell" })
                    m.remove(key);
                m_unpainted.remove(id);
                if (control)
                {
                    const QVariantMap known = controllerDefaults(m.value("source").toString(), m.value("device").toString(),
                                                                 m.value("channel").toUInt(), true);
                    if (known.contains("onValue") && known.value("controller") == m.value("controller"))
                    {
                        for (const char *key : { "onValue", "onChannel", "pausedValue", "pausedChannel", "offValue",
                                                 "offChannel" })
                            if (props.contains(key) == false)
                                m.insert(key, known.value(key));
                    }
                    else
                    {
                        m.insert("offValue", 0);
                        m.insert("offChannel", 0);
                    }
                }
            }
            else if (control || link || drives)
            {
                // (learnt again on another controller: its LEDs light in
                // the ways of that one, solid, pulsing; the colour after)
                if (control && before.value("controller") != m.value("controller"))
                {
                    const QVariantMap known = controllerDefaults(m.value("source").toString(), m.value("device").toString(),
                                                                 m.value("channel").toUInt(), true);
                    if (known.contains("onValue") && known.value("controller") == m.value("controller"))
                        for (const char *key : { "onChannel", "pausedChannel", "offChannel" })
                            if (props.contains(key) == false)
                                m.insert(key, known.value(key));
                }
                settleLink(m, control || link);
                // (linked anew to an empty playback: its colour, whole, later)
                if (control || link)
                {
                    if (m.value("ledFrom").toString().isEmpty() == false && linkColour(m).isEmpty())
                        m_unpainted.insert(id);
                    else
                        m_unpainted.remove(id);
                }
            }
        }
        normalizeMapping(m);
        m_sentFeedback.remove(id);
        m_heldAs.remove(id);
        m_music.remove(id);
        // a fader that picks up starts again (a motorised one is sent again)
        m_applied.remove(id);
        m_physical.remove(id);
        m_touch.remove(id);
        m_core->doc()->setModified();
        emit mappingsChanged();
        return;
    }
}

void ControlMapper::removeMapping(int id)
{
    releaseMusic(id);
    for (int i = 0; i < m_mappings.count(); i++)
    {
        if (m_mappings.at(i).value("id").toInt() == id)
        {
            // its LED goes off; another mapping of the same control lights it again
            lightOff(m_mappings.at(i));
            m_mappings.removeAt(i);
            m_sentFeedback.clear();
            m_pressed.remove(id);
            m_heldAs.remove(id);
            m_music.remove(id);
            m_flashScene.remove(id);
            m_animatedLed.remove(id);
            m_unpainted.remove(id);
            m_applied.remove(id);
            m_physical.remove(id);
            m_touch.remove(id);
            // the control it was learning has nothing to go to
            if (id == m_learnSourceOf)
                dropPendingLearn();
            m_core->doc()->setModified();
            emit mappingsChanged();
            return;
        }
    }
}

int ControlMapper::duplicateMapping(int id)
{
    QVariantMap m = mapping(id);
    if (m.isEmpty())
        return -1;
    m.remove("id");
    return addMapping(m);
}

QVariantMap ControlMapper::mapping(int id) const
{
    for (const QVariantMap &m : m_mappings)
        if (m.value("id").toInt() == id)
            return m;
    return QVariantMap();
}

int ControlMapper::countFor(const QVariantMap &target) const
{
    int count = 0;
    for (const QVariantMap &m : m_mappings)
    {
        bool same = m.value("target") == target.value("target");
        for (const char *key : { "functionId", "zoneId", "index", "mixerId", "page", "section", "cell", "paletteId", "groupId",
                                 "pbPage", "slot", "cue", "pageId", "showPageId", "oscHost", "oscPort", "oscPath", "oscValue",
                                 "midiDevice", "midiKind", "midiChannel", "midiNumber", "midiValue" })
            if (target.contains(key) && m.value(key) != target.value(key))
                same = false;
        if (same)
            count++;
    }
    return count;
}

void ControlMapper::clear()
{
    lightsOff();
    m_mappings.clear();
    m_unpainted.clear();
    m_sentFeedback.clear();
    m_pressed.clear();
    m_heldAs.clear();
    m_music.clear();
    m_groupBank = m_sceneBank = 0;
    m_flashScene.clear();
    m_flashPressed.clear();
    m_mixerFlashes.clear();
    m_applied.clear();
    m_physical.clear();
    m_touch.clear();
    m_sceneOn.clear();
    m_fadeOutUntil.clear();
    m_animatedLed.clear();
    m_keysDown.clear();
    m_lastId = 0;
    // a control being learnt was for a mapping or a target of that show (the
    // next show reuses the IDs)
    dropPendingLearn();
    emit mappingsChanged();
}

void ControlMapper::slotFunctionRemoved(quint32 functionId)
{
    bool changed = false;
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("functionId", -1).toInt() < 0 || m.value("functionId").toUInt() != functionId)
            continue;
        // a function made later may get its ID: this drives nothing, not that
        // one (and a playback GO doesn't fall back on the slot it says either)
        m.insert("functionId", -1);
        if (isFunctionTarget(m.value("target").toString()))
            m.insert("slot", -1);
        m_sentFeedback.remove(m.value("id").toInt());
        changed = true;
    }
    if (changed)
        emit mappingsChanged();
}

void ControlMapper::slotFixtureGroupRemoved(quint32 groupId)
{
    // a mixer or a palette on that group drives nothing (-2), not the next
    // group made, which may get its ID (-1 is all the fixtures: not that either)
    bool changed = false;
    for (QVariantMap &m : m_mappings)
    {
        bool gone = false;
        for (const char *key : { "mixerId", "groupId" })
        {
            if (m.value(key, -1).toInt() >= 0 && m.value(key).toUInt() == groupId)
            {
                m.insert(key, -2);
                gone = true;
            }
        }
        if (gone)
        {
            m_sentFeedback.remove(m.value("id").toInt());
            changed = true;
        }
    }
    if (changed)
        emit mappingsChanged();
}

void ControlMapper::slotZonesAboutToBeRemoved(const QModelIndex &parent, int first, int last)
{
    Q_UNUSED(parent);
    QSet<int> gone;
    for (int i = first; i <= last; i++)
        if (Zone *zone = m_core->zones()->zone(i))
            gone.insert(int(zone->id()));

    bool changed = false;
    for (QVariantMap &m : m_mappings)
    {
        if (m.contains("zoneId") == false || m.value("zoneId").toInt() < 0 || gone.contains(m.value("zoneId").toInt()) == false)
            continue;
        // the next group made gets its ID: this drives no group (not "all
        // groups", -1, either)
        m.insert("zoneId", DELETED_GROUP);
        m_sentFeedback.remove(m.value("id").toInt());
        m_applied.remove(m.value("id").toInt());
        m_physical.remove(m.value("id").toInt());
        changed = true;
    }
    if (changed)
        emit mappingsChanged();
}

int ControlMapper::surfacePageOf(const QVariantMap &m) const
{
    // the IDs of the sections are unique in the whole SHOW: on the page the
    // mapping says, or wherever that page went (pages moved or deleted)
    ShowSurface *surface = m_core->surface();
    const QString section = m.value("section").toString();
    if (surface == nullptr || section.isEmpty())
        return -1;
    const int page = m.value("page").toInt();
    if (surface->section(page, section).isEmpty() == false)
        return page;
    for (int p = 0; p < surface->pageCount(); p++)
        if (p != page && surface->section(p, section).isEmpty() == false)
            return p;
    return -1;
}

QVariantMap ControlMapper::surfaceFaderItem(const QVariantMap &m) const
{
    const int page = surfacePageOf(m);
    if (page < 0)
        return QVariantMap();
    return m_core->surface()->item(page, m.value("section").toString(), m.value("cell").toInt());
}

void ControlMapper::settleShowPages(const QStringList &made)
{
    ShowSurface *surface = m_core->surface();
    if (surface == nullptr)
        return;
    bool changed = false;
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("target").toString() != QLatin1String("showPage"))
            continue;
        const QString page = m.value("showPageId").toString();
        if (page.isEmpty() || page == QLatin1String("p-1") || (surface->pageIndex(page) >= 0 && made.contains(page) == false))
            continue;
        // ("p-1": an ID no page ever gets, as checkLoaded() keeps them)
        m.insert("showPageId", QStringLiteral("p-1"));
        m_sentFeedback.remove(m.value("id").toInt());
        changed = true;
    }
    if (changed)
        emit mappingsChanged();
}

void ControlMapper::slotSurfacePagesChanged()
{
    // a fader of the SHOW is learnt with the index of its page: it follows
    // the page (the mappings list, the badges of learn mode, the file)
    bool changed = false;
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("target").toString() != "surfaceFader")
            continue;
        const int page = surfacePageOf(m);
        if (page < 0 || page == m.value("page").toInt())
            continue;
        m.insert("page", page);
        changed = true;
    }
    // (the colours of the SHOW) the LEDs linked to its buttons follow them:
    // a new colour, a button moved
    if (syncLinkedLeds(false))
        changed = true;
    if (changed)
        emit mappingsChanged();
}

void ControlMapper::slotCellsMoved(const QHash<QPair<QString, int>, QPair<QString, int>> &moved)
{
    bool changed = false;
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("target").toString() != "surfaceFader")
            continue;
        const auto it = moved.constFind({ m.value("section").toString(), m.value("cell").toInt() });
        if (it == moved.cend() || it.key() == it.value())
            continue;
        m.insert("section", it->first);
        m.insert("cell", it->second);
        changed = true;
    }
    if (changed)
        emit mappingsChanged();
}

void ControlMapper::slotNamesChanged()
{
    // (a show opened renames many things at once: told once)
    if (m_mappings.isEmpty() || m_namesPending)
        return;
    m_namesPending = true;
    QMetaObject::invokeMethod(this, [this]() {
        m_namesPending = false;
        emit mappingsChanged();
    }, Qt::QueuedConnection);
}

void ControlMapper::slotZonesChanged()
{
    for (int i = 0; i < m_core->zones()->count(); i++)
        if (Zone *zone = m_core->zones()->zone(i))
            connect(zone, &Zone::nameChanged, this, &ControlMapper::slotNamesChanged, Qt::UniqueConnection);
}

bool ControlMapper::followPlaybackPages(QVariantMap &target, const QList<int> &newIndexes,
                                        const QHash<int, quint32> &removedSlots)
{
    // a slot of a page given by its index (-1, the current page, is no page)
    const QString kind = target.value("target").toString();
    const int page = target.value("pbPage", -1).toInt();
    if (isSlotTarget(kind) == false || page < 0 || page >= newIndexes.count())
        return false;
    const int now = newIndexes.at(page);
    if (now == page)
        return false;
    if (now >= 0)
    {
        target.insert("pbPage", now);
        return true;
    }

    // its page was deleted: never the slot of another page
    target.insert("pbPage", -1);
    const int slot = target.value("slot", -1).toInt();
    if (isFunctionTarget(kind) && (target.value("functionId", -1).toInt() >= 0 || removedSlots.contains(slot)))
    {
        if (target.value("functionId", -1).toInt() < 0)
            target.insert("functionId", int(removedSlots.value(slot)));
    }
    else
    {
        target.insert("slot", -1);
    }
    return true;
}

void ControlMapper::slotPlaybackPagesRenumbered(const QList<int> &newIndexes, const QHash<int, quint32> &removedSlots)
{
    bool changed = false;
    for (QVariantMap &m : m_mappings)
    {
        if (followPlaybackPages(m, newIndexes, removedSlots) == false)
            continue;
        // what it shows and where its fader is are of another target now
        const int id = m.value("id").toInt();
        m_sentFeedback.remove(id);
        m_applied.remove(id);
        m_physical.remove(id);
        changed = true;
    }
    if (changed)
    {
        m_core->doc()->setModified();
        emit mappingsChanged();
    }
}

QString ControlMapper::describeMidi(quint32 channel)
{
    int midiChannel = int(channel >> 12) + 1;
    quint32 ch = channel & 0x0FFF;
    QString what;
    if (ch <= 127)
        what = tr("CC %1").arg(ch);
    else if (ch <= 255)
        what = tr("Note %1").arg(ch - 128);
    else if (ch <= 383)
        what = tr("Aftertouch %1").arg(ch - 256);
    else if (ch <= 511)
        what = tr("Program %1").arg(ch - 384);
    else if (ch == 512)
        what = tr("Channel aftertouch");
    else if (ch == 513)
        what = tr("Pitch wheel");
    else
        what = QString("MIDI %1").arg(ch);
    return tr("%1 · ch %2").arg(what).arg(midiChannel);
}

QString ControlMapper::describeSource(const QVariantMap &m) const
{
    // (bancos: the word on the controllers, in every language)
    if (m.value("shift").toBool())
    {
        QVariantMap alone = m;
        alone.remove("shift");
        return QStringLiteral("Shift + ") + describeSource(alone);
    }
    QString source = m.value("source").toString();
    QString device = m.value("device").toString().section('|', 1);
    if (device.isEmpty())
        device = tr("any device");

    // (a key mapping on Pause, learnt before it was the show stop's)
    if (onPauseKey(m))
        return tr("Key PAUSE (instead of the show stop)");
    if (source == "key")
        return tr("Key %1").arg(m.value("key").toString().toUpper());
    if (source == "audio")
        return tr("Music · %1").arg(MusicLevels::name(m.value("channel").toInt()));
    if (source == "osc")
        return QString("OSC %1 · %2").arg(m.value("key").toString(), device);
    if (source == "midi")
        return QString("MIDI %1 · %2").arg(describeMidi(m.value("channel").toUInt()), device);
    return QString("DMX %1 · %2").arg(m.value("channel").toUInt() + 1).arg(device);
}

QString ControlMapper::describeTarget(const QVariantMap &m) const
{
    QString target = m.value("target").toString();
    // (the list of targets is made once, not for each mapping)
    if (m_targetNames.isEmpty())
    {
        for (const QVariant &v : targets())
            m_targetNames.insert(v.toMap().value("target").toString(), v.toMap().value("name").toString());
    }
    const QString name = m_targetNames.value(target, target);

    QString detail;
    if (Function *f = m_core->doc()->function(m.value("functionId").toUInt()))
    {
        if (isSceneTarget(target))
            detail = f->name();
    }
    if (onSelectedScene(m))
        detail = tr("the selected scene");
    Zone *zone = m_core->zones()->zoneById(m.value("zoneId").toUInt());
    const int zoneId = m.value("zoneId").toInt();
    if (target == "sceneIndex")
        detail = QString("%1 · %2").arg(zone ? zone->name() : tr("no group")).arg(m.value("index").toInt() + 1);
    else if (target == "groupMaster" || target.startsWith("group"))
        detail = zone ? zone->name() : zoneId == ALL_GROUPS && isButton(target) ? tr("all groups")
                                     : zoneId == DELETED_GROUP ? tr("no group") : QString();
    if (target.startsWith("mixer"))
        detail = m_core->mixer()->mixerName(m.value("mixerId").toInt());
    if (target == "fadeToBlack")
    {
        const int ms = SafetyManager::fadeToBlackTime(m);
        detail = tr("%1 s").arg(QLocale().toString(ms / 1000.0, 'f', ms % 1000 == 0 ? 0 : 1));
    }
    if (target == "palette")
    {
        const QVariantMap palette = m_core->palettes()->palette(m.value("paletteId").toInt());
        detail = palette.value("name").toString();
        if (FixtureGroup *group = m_core->doc()->fixtureGroup(quint32(m.value("groupId", -1).toInt())))
            detail += " · " + group->name();
    }
    // (barra de pestañas · ola 2) its tab; one of a newer version, as it is
    if (target == "appPage")
    {
        const QString page = m.value("pageId").toString();
        for (const QVariant &v : pages(page))
            if (v.toMap().value("id").toString() == page)
                detail = v.toMap().value("name").toString();
    }
    // (ola 3) its page of the SHOW, by its name now; one deleted, so
    if (target == "showPage")
    {
        const QString page = m.value("showPageId").toString();
        const int index = m_core->surface() != nullptr ? m_core->surface()->pageIndex(page) : -1;
        if (index >= 0)
            detail = m_core->surface()->pages().at(index).toMap().value("name").toString();
        else if (page.isEmpty() == false)
            detail = tr("deleted page");
    }
    if (MessageSender::isMessage(target))
        detail = MessageSender::describe(m);
    if (target == "surfaceFader")
    {
        const int page = surfacePageOf(m);
        QVariantMap item = surfaceFaderItem(m);
        detail = item.value("label").toString().isEmpty()
                ? tr("page %1, fader %2").arg((page >= 0 ? page : m.value("page").toInt()) + 1).arg(m.value("cell").toInt() + 1)
                : item.value("label").toString();
    }
    if (target.startsWith("playback"))
    {
        // "current page · 3 · Song 1", "page 2 · 3", or the function it drives
        const int pbPage = m.value("pbPage", -1).toInt();
        const int slot = m.value("slot").toInt();
        if (target == "playbackPage")
        {
            detail = pbPage < 0 ? tr("current page") : tr("page %1").arg(pbPage + 1);
        }
        else if (isSlotTarget(target))
        {
            const int fid = isFunctionTarget(target) ? m.value("functionId", -1).toInt() : -1;
            Function *f = fid >= 0 ? m_core->doc()->function(quint32(fid)) : nullptr;
            if (f != nullptr)
            {
                detail = f->name();
            }
            else if (fid >= 0)
            {
                // (it drives that function only: nothing now)
                detail = tr("deleted scene");
            }
            else if (slot < 0)
            {
                // (a SHOW cuelist button without its cuelist)
                detail = tr("no cuelist");
            }
            else
            {
                detail = (pbPage < 0 ? tr("current page") : tr("page %1").arg(pbPage + 1)) + " · " + QString::number(slot + 1);
                const QString loaded = m_core->playbacks()->slotInfo(pbPage, slot).value("name").toString();
                if (loaded.isEmpty() == false)
                    detail += " · " + loaded;
            }
            // a cue of a cuelist by its number (it is bound to that cue), a
            // cue of a slot by its place
            const Cuelist *cuelist = qobject_cast<const Cuelist *>(f);
            if (target == "playbackGoTo" && cuelist != nullptr && m.value("cueUid", 0).toUInt() != 0)
            {
                const int index = cueIndexOf(m);
                detail += " · " + tr("cue %1").arg(index >= 0 ? Cuelist::numberToString(cuelist->cueAt(index).number)
                                                              : QStringLiteral("?"));
            }
            else if (target == "playbackGoTo")
            {
                detail += " · " + tr("cue %1").arg(m.value("cue").toInt() + 1);
            }
        }
    }
    return detail.isEmpty() ? name : name + " — " + detail;
}

/*********************************************************************
 * Learn
 *********************************************************************/

bool ControlMapper::learnMode() const
{
    return m_learnMode;
}

void ControlMapper::setLearnMode(bool enable)
{
    if (enable == m_learnMode)
        return;
    m_learnMode = enable;
    if (enable == false)
    {
        m_pendingTarget.clear();
        m_learnSourceOf = -1;
    }
    emit learnChanged();
}

QVariantMap ControlMapper::pendingTarget() const
{
    return m_pendingTarget;
}

void ControlMapper::startLearn(const QVariantMap &target)
{
    m_pendingTarget = target;
    m_learnSourceOf = -1;
    emit learnChanged();
}

void ControlMapper::learnSource(int id)
{
    QVariantMap m = mapping(id);
    if (m.isEmpty())
        return;
    m_learnSourceOf = id;
    m_pendingTarget = m;
    emit learnChanged();
}

void ControlMapper::cancelLearn()
{
    m_pendingTarget.clear();
    m_learnSourceOf = -1;
    emit learnChanged();
}

/** What keeps the show safe: the music never drives it */
static bool isForHand(const QString &target)
{
    static const QStringList targets({ "armEffects", "showStop", "blackout", "stopAll", "fadeToBlack", "recoverStopped" });
    return targets.contains(target);
}

/** The level of what plays: up from zero, it may fire a protected effect */
static bool isLevel(const QString &target)
{
    static const QStringList targets({ "playbackFader", "surfaceFader", "grandMaster", "groupMaster", "sceneDimmer" });
    return targets.contains(target);
}

void ControlMapper::learnMusic(int band)
{
    if (m_pendingTarget.isEmpty() || band < 0 || band >= MusicLevels::BandCount)
        return;
    if (isForHand(m_pendingTarget.value("target").toString()))
    {
        emit message(tr("The music can't drive this: choose a control of your device"));
        return;
    }
    handleInput(QStringLiteral("audio"), QString(), quint32(band), QString(), 255);
}

void ControlMapper::dropPendingLearn()
{
    if (m_pendingTarget.isEmpty() && m_learnSourceOf < 0)
        return;
    cancelLearn();
}

/*********************************************************************
 * Input
 *********************************************************************/

void ControlMapper::log(const QString &direction, const QString &device, const QString &text, int value)
{
    QVariantMap entry;
    entry.insert("time", QTime::currentTime().toString("HH:mm:ss.zzz"));
    entry.insert("direction", direction);
    entry.insert("device", device.section('|', 1));
    entry.insert("text", text);
    entry.insert("value", value);
    entry.insert("serial", ++m_monitorSerial);
    m_monitor.prepend(entry);
    while (m_monitor.count() > MONITOR_SIZE)
        m_monitor.removeLast();
    emit monitorChanged();
}

QVariantList ControlMapper::monitor() const
{
    QVariantList list;
    for (const QVariantMap &m : m_monitor)
        list.append(m);
    return list;
}

void ControlMapper::clearMonitor()
{
    m_monitor.clear();
    emit monitorChanged();
}

int ControlMapper::activity() const
{
    return m_activity;
}

void ControlMapper::slotInputValueChanged(quint32 universe, quint32 channel, uchar value, const QString &key)
{
    // (Parte 2 · 4: a message queued before its device went, come after:
    // nothing, its press must not press again what was let go of)
    const InputPatch *patch = m_core->doc()->inputOutputMap()->inputPatch(universe);
    if (patch != nullptr && patch->lineGone())
        return;
    QString kind;
    QString device = deviceKeyOf(universe, &kind);
    if (device.isEmpty())
        return;
    // MIDI beat clock and the timecodes: far too many messages, and not a control
    if ((kind == "midi" && (channel & 0x0FFF) >= 529) || key.startsWith(QLatin1String("arttc:")))
        return;
    handleInput(kind, device, channel, kind == "osc" ? key : QString(), value);
}

bool ControlMapper::keyEvent(const QString &key, bool pressed)
{
    if (key.isEmpty())
        return false;
    bool used = m_pendingTarget.isEmpty() == false;
    if (used == false)
    {
        for (const QVariantMap &m : m_mappings)
            if (m.value("source") == "key" && m.value("key").toString().compare(key, Qt::CaseInsensitive) == 0)
                used = true;
    }
    if (used)
    {
        // (the keys held down: let go of when the window loses the keyboard)
        if (pressed)
            m_keysDown.insert(key.toLower());
        else
            m_keysDown.remove(key.toLower());
        handleInput("key", QString(), 0, key.toLower(), pressed ? 255 : 0);
    }
    return used;
}

void ControlMapper::releaseHeldKeys()
{
    const QSet<QString> down = m_keysDown;
    for (const QString &key : down)
        keyEvent(key, false);
}

bool ControlMapper::onPauseKey(const QVariantMap &m)
{
    return m.value("source") == "key" && m.value("key").toString().compare("pause", Qt::CaseInsensitive) == 0;
}

bool ControlMapper::pauseMapped() const
{
    return std::any_of(m_mappings.cbegin(), m_mappings.cend(), onPauseKey);
}

void ControlMapper::tellPauseKey()
{
    QStringList targets;
    for (const QVariantMap &m : std::as_const(m_mappings))
    {
        if (onPauseKey(m))
            targets.append(describeTarget(m));
    }
    if (targets.isEmpty() == false)
        emit message(tr("This show maps the Pause key (%1): Pause does that and not the show stop, which goes on with a "
                        "SHOW button, a pad or the phone. Delete that mapping in Mappings to have the show stop on Pause")
                         .arg(targets.join(", ")));
}

QString ControlMapper::keyName(int key)
{
    switch (key)
    {
        case Qt::Key_unknown:
        case Qt::Key_Escape:
        case Qt::Key_Shift:
        case Qt::Key_Control:
        case Qt::Key_Alt:
        case Qt::Key_AltGr:
        case Qt::Key_Meta:
        case Qt::Key_CapsLock:
        case Qt::Key_NumLock:
        case Qt::Key_ScrollLock:
        // (the show stop has it: never learnt; a show that mapped it before
        // keeps it, eventFilter)
        case Qt::Key_Pause:
            return QString();
        default:
            return QKeySequence(key).toString(QKeySequence::PortableText);
    }
}

bool ControlMapper::eventFilter(QObject *obj, QEvent *event)
{
    QEvent::Type type = event->type();
    // (another translation: the names of the targets in it)
    if (type == QEvent::LanguageChange)
        m_targetNames.clear();
    // the window lost the keyboard (another program, a dialog of the
    // system): the release of a key held now goes elsewhere. The keys held
    // are let go of (a show stop held on would toggle all the same; a flash
    // would stay on)
    if ((type == QEvent::FocusOut && obj->isWindowType()) ||
        (type == QEvent::ApplicationStateChange &&
         static_cast<QApplicationStateChangeEvent *>(event)->applicationState() != Qt::ApplicationActive))
    {
        releaseHeldKeys();
        return false;
    }
    if (type != QEvent::KeyPress && type != QEvent::KeyRelease && type != QEvent::ShortcutOverride)
        return false;

    QKeyEvent *ke = static_cast<QKeyEvent *>(event);
    // a show of before that maps Pause: it keeps the key, as it was (the
    // show stop has its SHOW buttons, pads and the phone; said when it
    // opened). Never learnt, though: in learn mode it does nothing
    const bool pauseKept = ke->key() == Qt::Key_Pause && pauseMapped();
    if (pauseKept && m_pendingTarget.isEmpty() == false)
    {
        if (type == QEvent::ShortcutOverride)
            event->accept();
        return true;
    }
    // the Pause key: the show stop (on any page, with any modifier, while
    // typing too: a safety light). Never a shortcut nor a mapping, also in
    // learn mode; once, from the window. It can't be held: a PC keyboard
    // sends no release of its own for it (Windows sends its release with its
    // press, however long it is held). Pressed twice, it toggles the show
    // stop; its releases and auto-repeats count for nothing
    if (ke->key() == Qt::Key_Pause && pauseKept == false)
    {
        if (type == QEvent::ShortcutOverride)
        {
            event->accept();
            return true;
        }
        if (obj->isWindowType() && type == QEvent::KeyPress && ke->isAutoRepeat() == false &&
            m_core->safety() != nullptr)
            m_core->safety()->pressShowStopKey();
        return true;
    }
    // a key whose press the mappings took keeps its release and its
    // auto-repeats, wherever the keyboard went since («Ir a una pestaña» to
    // Programar gives it to the command line on that press). A first press
    // goes on as always
    {
        const QString down = (pauseKept ? QStringLiteral("Pause") : keyName(ke->key())).toLower();
        if (down.isEmpty() == false && m_keysDown.contains(down) &&
            (type == QEvent::KeyRelease || ke->isAutoRepeat()))
        {
            if (type == QEvent::ShortcutOverride)
                event->accept();
            else if (type == QEvent::KeyRelease && ke->isAutoRepeat() == false && obj->isWindowType())
            {
                keyEvent(down, false);
                // (its mapping went while it was held: never kept for ever)
                m_keysDown.remove(down);
            }
            return true;
        }
    }
    if (ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return false;
    // typing in a text field
    QObject *focus = QGuiApplication::focusObject();
    if (focus && (focus->inherits("QQuickTextInput") || focus->inherits("QQuickTextEdit")))
    {
        // (Enter gave its text: Esc doesn't take it back any more)
        if (type == QEvent::KeyRelease && (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter))
            keepFieldText(focus);
        return false;
    }

    // (keyName never gives Pause: nothing learns it)
    QString key = pauseKept ? QStringLiteral("Pause") : keyName(ke->key());
    if (key.isEmpty())
        return false;
    bool used = m_pendingTarget.isEmpty() == false;
    for (int i = 0; used == false && i < m_mappings.count(); i++)
        used = m_mappings.at(i).value("source") == "key" &&
               m_mappings.at(i).value("key").toString().compare(key, Qt::CaseInsensitive) == 0;
    if (used == false)
        return false;

    // a mapped key isn't a shortcut of the app
    if (type == QEvent::ShortcutOverride)
    {
        event->accept();
        return true;
    }
    // the window gets the key first, then its items: use it once
    if (obj->isWindowType() == false)
        return true;
    if (ke->isAutoRepeat() == false)
        keyEvent(key, type == QEvent::KeyPress);
    return true;
}

/** An RGB pad whose MIDI channel is its brightness (1-7), pulsing or blinking */
static bool isDimmedPad(const QVariantMap &props)
{
    const QString controller = props.value("controller").toString();
    return (controller == "apcmini2" || controller == "smcpad") && ControlMapper::isRgbPad(props);
}

/** The LEDs of a pad that arms the special effects (or, $showStop, puts the
 *  show stop), learnt on a known controller ($props: its source, channel
 *  and controller): red while they are armed (never the green of what
 *  plays), dark when they are not; the show stop red while it is on, red
 *  blinking while it is held. A button with a single LED keeps its own (on,
 *  blinking). (Not tried on the controllers) */
static void armLeds(QVariantMap &props, bool showStop = false)
{
    const QString controller = props.value("controller").toString();
    const quint32 channel = props.value("channel").toUInt();
    const int code = int(channel & 0x0FFF);
    // the pads of the APC mini (notes 0-63 on MIDI channel 1): 1 green, 3 red, 5 yellow
    const bool miniPad = controller == "apcmini" && props.value("source").toString() == "midi" &&
                         (channel >> 12) == 0 && code >= 128 && code <= 128 + 63;
    int on = 0;
    int onChannel = 0;
    // (held, the show stop: red blinking; the arming is never paused: as on)
    int paused = 0;
    int pausedChannel = 0;
    if (isDimmedPad(props))
    {
        // red, at 100 % (blinking: 1/4)
        on = 5;
        onChannel = 7;
        paused = 5;
        pausedChannel = showStop ? 14 : onChannel;
    }
    else if (controller == "apc40mk2" && ControlMapper::isRgbPad(props))
    {
        // red, solid (blinking: 1/4)
        on = 5;
        onChannel = 1;
        paused = 5;
        pausedChannel = showStop ? 14 : onChannel;
    }
    else if (miniPad)
    {
        // red (red blinking)
        on = 3;
        paused = showStop ? 4 : on;
    }
    else
    {
        return;
    }
    props.insert("onValue", on);
    props.insert("onChannel", onChannel);
    props.insert("pausedValue", paused);
    props.insert("pausedChannel", pausedChannel);
    props.insert("offValue", 0);
    props.insert("offChannel", 0);
}

/** The LEDs of a pad that brings back what Stop all stopped, learnt on a
 *  known controller: yellow, pulsing, while it can (its 10 s), dark when
 *  not. A button with a single LED keeps its own. (Not tried on the
 *  controllers) */
static void recallLeds(QVariantMap &props)
{
    const QString controller = props.value("controller").toString();
    const quint32 channel = props.value("channel").toUInt();
    const int code = int(channel & 0x0FFF);
    const bool miniPad = controller == "apcmini" && props.value("source").toString() == "midi" &&
                         (channel >> 12) == 0 && code >= 128 && code <= 128 + 63;
    int on = 0;
    int onChannel = 0;
    if (isDimmedPad(props) || (controller == "apc40mk2" && ControlMapper::isRgbPad(props)))
    {
        // yellow, pulsing
        on = 13;
        onChannel = 10;
    }
    else if (miniPad)
    {
        // yellow
        on = 5;
    }
    else
    {
        return;
    }
    props.insert("onValue", on);
    props.insert("onChannel", onChannel);
    props.insert("pausedValue", on);
    props.insert("pausedChannel", onChannel);
    props.insert("offValue", 0);
    props.insert("offChannel", 0);
}

/** Parte 2 · 5: the LEDs of the health pad, learnt on a known controller:
 *  dark when all is well (a lit green pad is «playing» in the templates),
 *  an error not seen yet ("on"), only warnings ("paused"), errors all seen
 *  ("fade"). Never the colours of Part 1 (the arming red, the show stop red
 *  blinking, the recall yellow pulsing): on the RGB pads of the APC mini mk2
 *  and the APC40 mkII magenta blinking, orange, magenta; the first APC mini
 *  has three colours only: red blinking, yellow blinking, red (keep it away
 *  from the arm pad). The other buttons of these three controllers have one
 *  LED, 1 on and 2 blinking (controllerDefaults; on the APC40 mkII only Clip
 *  Stop blinks, its other single LEDs just light): blinking, on, on, as a
 *  pad (w5led). A control that is not a note (a fader, a knob): as
 *  controllerDefaults gave it, the fourth state as on. (Not tried on the
 *  controllers) */
static void healthLeds(QVariantMap &props)
{
    const QString controller = props.value("controller").toString();
    const quint32 channel = props.value("channel").toUInt();
    const int code = int(channel & 0x0FFF);
    const bool miniPad = controller == "apcmini" && props.value("source").toString() == "midi" &&
                         (channel >> 12) == 0 && code >= 128 && code <= 128 + 63;
    // (the palette of the mk2 and the APC40 mkII: 53 magenta, 9 orange)
    if (isDimmedPad(props))
    {
        // full brightness 7, blinking 14
        props.insert("onValue", 53);
        props.insert("onChannel", 14);
        props.insert("pausedValue", 9);
        props.insert("pausedChannel", 7);
        props.insert("fadeValue", 53);
        props.insert("fadeChannel", 7);
    }
    else if (controller == "apc40mk2" && ControlMapper::isRgbPad(props))
    {
        // solid on the channel of the control (1), blinking 14
        props.insert("onValue", 53);
        props.insert("onChannel", 14);
        props.insert("pausedValue", 9);
        props.insert("pausedChannel", 1);
        props.insert("fadeValue", 53);
        props.insert("fadeChannel", 1);
    }
    else if (miniPad)
    {
        // 3 red, 4 red blinking, 6 yellow blinking
        props.insert("onValue", 4);
        props.insert("onChannel", 0);
        props.insert("pausedValue", 6);
        props.insert("pausedChannel", 0);
        props.insert("fadeValue", 3);
        props.insert("fadeChannel", 0);
    }
    else if ((controller == "apcmini" || controller == "apcmini2" || controller == "apc40mk2") &&
             props.value("source").toString() == "midi" && code >= 128 && code <= 255)
    {
        // a button with one LED (no colour, no way of its own on a channel):
        // an error not seen blinks (2) where the button can blink, only
        // warnings and errors all seen on
        props.insert("onValue", 2);
        props.insert("onChannel", 0);
        props.insert("pausedValue", 1);
        props.insert("pausedChannel", 0);
        props.insert("fadeValue", 1);
        props.insert("fadeChannel", 0);
    }
    else
    {
        // (not a note: as controllerDefaults gave it)
        props.insert("fadeValue", props.value("onValue", 127));
        props.insert("fadeChannel", props.value("onChannel", 0));
        return;
    }
    props.insert("offValue", 0);
    props.insert("offChannel", 0);
}

/** The LEDs of a mapping on a known controller ($props, with the ones of
 *  controllerDefaults()) whose $target has colours of its own: the arming of
 *  the special effects and the show stop red, bringing back what Stop all
 *  stopped yellow, the health pilot its three */
static void targetLeds(QVariantMap &props, const QString &target)
{
    if (target == "armEffects" || target == "showStop")
        armLeds(props, target == "showStop");
    else if (target == "recoverStopped")
        recallLeds(props);
    else if (target == "health")
        healthLeds(props);
}

void ControlMapper::handleInput(const QString &source, const QString &device, quint32 channel,
                                const QString &key, uchar value)
{
    // Parte 2 · 2 (w2a): a MIDI controller or a key in the hand of the
    // operator: what it starts ends the offer after a crash (not OSC or DMX
    // input: another program, another desk)
    // Parte 2 · 4: a device that went (unplugged): what it sent before it
    // went and comes now is dropped until it is back (what it held was let
    // go of: a press queued must not press it again)
    if (device.isEmpty() == false && m_gone.contains(device))
        return;
    const LiveResume::HandStart byHand(m_core != nullptr ? m_core->liveResume() : nullptr,
                                       source == "midi" ? "midi" : source == "key" ? "keyboard" : nullptr);
    QString text = source == "midi" ? describeMidi(channel)
                 : source == "osc" ? key
                 : source == "key" ? tr("Key %1").arg(key.toUpper())
                 : source == "audio" ? MusicLevels::name(int(channel))
                 : QString("DMX %1").arg(channel + 1);
    log("in", device, text, source == "midi" ? midiValue(value) : int(value));
    m_activity++;
    emit activityChanged();

    const auto moves = [&](const QVariantMap &m) {
        if (m.value("source").toString() != source)
            return false;
        const QString mDevice = m.value("device").toString();
        // (keys come from no device)
        if (source != "key" && mDevice.isEmpty() == false && mDevice != device)
            return false;
        if (source == "osc" || source == "key")
            return m.value("key").toString().compare(key, Qt::CaseInsensitive) == 0;
        return m.value("channel").toUInt() == channel;
    };

    // learning: the first control that moves (a press, for a button)
    if (m_pendingTarget.isEmpty() == false)
    {
        // (bancos) but Shift: held, the control after it is learnt with it
        const bool learnsShift = m_pendingTarget.value("target").toString() == QLatin1String("shift");
        for (int i = 0; i < m_mappings.count() && learnsShift == false; i++)
        {
            if (m_mappings.at(i).value("target").toString() == QLatin1String("shift") && moves(m_mappings.at(i)))
            {
                apply(m_mappings.at(i), value);
                return;
            }
        }
        bool button = isButton(m_pendingTarget.value("target").toString());
        if (button && value == 0)
            return;

        QVariantMap props;
        props.insert("source", source);
        props.insert("device", device);
        props.insert("channel", channel);
        props.insert("key", key);
        props.insert("shift", m_shift && learnsShift == false && source != "audio");
        // (a hit of the music is short: what it presses is let go of after it)
        if (source == "audio" && button && m_learnSourceOf < 0)
            props.insert("mode", "flash");

        // a known controller: its kind, and the LEDs of a button (learning
        // the source of a mapping again keeps its LEDs)
        const QVariantMap known = controllerDefaults(source, device, channel, button && m_learnSourceOf < 0);
        for (auto it = known.cbegin(); it != known.cend(); ++it)
            props.insert(it.key(), it.value());
        if (known.contains("onValue"))
            targetLeds(props, m_pendingTarget.value("target").toString());

        int id = m_learnSourceOf;
        if (id >= 0)
        {
            updateMapping(id, props);
        }
        else
        {
            QVariantMap m = m_pendingTarget;
            for (auto it = props.cbegin(); it != props.cend(); ++it)
                m.insert(it.key(), it.value());
            // (the colours of the SHOW) a pad learnt from a button of the
            // SHOW or of a playback takes its colour (a colour pad, not one
            // of the safety: else it keeps the LEDs it has, unlinked)
            if (m.value("ledFrom").toString().isEmpty() == false)
                settleLink(m, true);
            id = addMapping(m);
            // (an empty playback: its colour, whole, when it has one)
            if (m.value("ledFrom").toString().isEmpty() == false && linkColour(m).isEmpty())
                m_unpainted.insert(id);
        }
        QVariantMap made = mapping(id);
        // (a fader is never held: only with Shift, from now on)
        // (nor a button by the music: it isn't over its threshold yet)
        m_pressed.insert(id, button && value > 0 && source != "audio");
        m_pendingTarget.clear();
        m_learnSourceOf = -1;
        emit learnChanged();
        emit learnt(describeSource(made) + "  →  " + describeTarget(made));
        return;
    }

    // (bancos) with Shift held, a control with a mapping for it does only
    // that one; a release goes to what the press was for
    bool shift = false;
    for (int i = 0; i < m_mappings.count() && m_shift && shift == false; i++)
        shift = m_mappings.at(i).value("shift").toBool() && moves(m_mappings.at(i));
    for (int i = 0; i < m_mappings.count(); i++)
    {
        const QVariantMap &m = m_mappings.at(i);
        if (moves(m) && (m.value("shift").toBool() == shift || m_pressed.value(m.value("id").toInt(), false)))
            apply(m, value);
    }
}

void ControlMapper::slotMusicMoved()
{
    const MusicLevels *music = m_core->music();
    // while the special effects are armed, nothing that may start a scene: only
    // a hand fires them
    const bool armed = m_core->safety() != nullptr && m_core->safety()->armed();
    // (what it moves isn't an edit of the show: it would put off its autosave)
    m_core->doc()->holdModified(true);
    // (a copy: what they drive may change the mappings)
    const QList<QVariantMap> mappings = m_mappings;
    for (const QVariantMap &m : mappings)
    {
        if (m.value("source").toString() != QLatin1String("audio"))
            continue;
        const int band = m.value("channel").toInt();
        const QString target = m.value("target").toString();
        const bool button = isButton(target);
        if (isForHand(target) || (armed && isLevel(target)))
            continue;
        const int value = button ? (music->isOver(band) && armed == false ? 255 : 0) : qRound(music->level(band) * 255.0);
        const int id = m.value("id").toInt();
        if (m_music.value(id, -1) == value)
            continue;
        m_music.insert(id, value);
        apply(m, uchar(value));
    }
    m_core->doc()->holdModified(false);
}

/*********************************************************************
 * Driving the targets
 *********************************************************************/

Zone *ControlMapper::zoneOwning(quint32 functionId) const
{
    ZoneManager *zones = m_core->zones();
    for (int i = 0; i < zones->count(); i++)
        if (zones->zone(i)->functionIDs().contains(functionId))
            return zones->zone(i);
    return nullptr;
}

bool ControlMapper::heldByFader(quint32 functionId) const
{
    return m_core->surface() != nullptr && m_core->surface()->holds(functionId);
}

quint32 ControlMapper::functionOf(const QVariantMap &m) const
{
    if (m.value("target").toString() == "sceneIndex")
    {
        Zone *zone = m_core->zones()->zoneById(m.value("zoneId").toUInt());
        if (zone == nullptr)
            return Function::invalidId();
        return zone->functionIDs().value(m.value("index").toInt(), Function::invalidId());
    }
    // the selected scene, whichever it is now (none yet: no function)
    if (onSelectedScene(m))
    {
        const int selected = m_core->zones()->selectedScene();
        return selected >= 0 ? quint32(selected) : Function::invalidId();
    }
    return m.value("functionId").toUInt();
}

bool ControlMapper::shiftHeld() const
{
    for (const QVariantMap &m : m_mappings)
        if (m.value("target").toString() == QLatin1String("shift") && m_pressed.value(m.value("id").toInt(), false))
            return true;
    return false;
}

void ControlMapper::settleShift()
{
    const bool shift = shiftHeld();
    if (shift == m_shift)
        return;
    m_shift = shift;
    m_shifted.clear();
    for (const QVariantMap &m : std::as_const(m_mappings))
        if (m.value("shift").toBool())
            m_shifted.insert(controlOf(m));
    for (const QVariantMap &m : std::as_const(m_mappings))
    {
        if (m_shifted.contains(controlOf(m)) == false)
            continue;
        const int id = m.value("id").toInt();
        if (m.value("shift").toBool() != shift)
            lightOff(m);
        m_sentFeedback.remove(id);
        m_applied.remove(id);
        m_physical.remove(id);
        m_touch.remove(id);
    }
}

int ControlMapper::bankCount(bool groups) const
{
    const ZoneManager *zones = m_core->zones();
    int count = groups ? zones->count() : 0;
    for (int i = 0; i < zones->count() && groups == false; i++)
        count = qMax(count, int(zones->zone(i)->functionIDs().count()));
    return qMax(1, (count + BANK_SIZE - 1) / BANK_SIZE);
}

int ControlMapper::bankNow(bool groups) const
{
    const int bank = groups ? m_groupBank : m_sceneBank;
    // (fewer groups or scenes since)
    return bank == 0 ? 0 : bank % bankCount(groups);
}

void ControlMapper::nextBank(bool groups)
{
    const int bank = (bankNow(groups) + 1) % bankCount(groups);
    (groups ? m_groupBank : m_sceneBank) = bank;
    emit message((groups ? tr("Controller: groups %1 to %2") : tr("Controller: scenes %1 to %2"))
                     .arg(bank * BANK_SIZE + 1).arg((bank + 1) * BANK_SIZE), false);
}

QVariantMap ControlMapper::banked(const QVariantMap &m) const
{
    if (m.value("bank").toBool() == false)
        return m;
    QVariantMap now = m;
    now.insert("index", m.value("index").toInt() + bankNow(false) * BANK_SIZE);
    const int further = bankNow(true) * BANK_SIZE;
    const ZoneManager *zones = m_core->zones();
    for (int i = 0; i < zones->count() && further > 0; i++)
    {
        if (int(zones->zone(i)->id()) != m.value("zoneId").toInt())
            continue;
        // (no group there: nothing, dark)
        now.insert("zoneId", i + further < zones->count() ? int(zones->zone(i + further)->id()) : DELETED_GROUP);
        break;
    }
    return now;
}

void ControlMapper::apply(const QVariantMap &stored, uchar value)
{
    const int id = stored.value("id").toInt();
    const QVariantMap m = m_heldAs.contains(id) ? m_heldAs.value(id) : banked(stored);
    QString target = m.value("target").toString();

    if (isButton(target))
    {
        bool pressed = value > 0;
        bool was = m_pressed.value(id, false);
        m_pressed.insert(id, pressed);
        if (pressed != was)
        {
            if (pressed && m.value("bank").toBool())
                m_heldAs.insert(id, m);
            else
                m_heldAs.remove(id);
            applyButton(m, pressed);
            // (the colours of the SHOW) a linked Stop all, tap or BeatGO
            // lights full while held: shown now, a short tap too (between
            // two ticks it would never show)
            if (heldLights(target) && m.value("ledFrom").toString().isEmpty() == false)
            {
                const QVariantMap now = mapping(id);
                QList<QVariantMap> devices;
                bool devicesRead = false;
                if (now.isEmpty() == false)
                    sendFeedback(now, m_clock.elapsed(), devices, devicesRead);
            }
        }
        return;
    }

    QString mode = m.value("mode").toString();
    qreal min, max;
    bool invert;
    rangeOf(m, min, max, invert);
    qreal step = qBound(1, m.value("step").toInt(), 100) / 100.0;
    bool loop = m.value("loop").toBool();

    if (mode == "absolute")
    {
        // a motorised fader already shows where the hand puts it: its motor
        // waits until it is still (slotFeedback), so it doesn't fight the hand
        if (m.value("feedback").toBool())
        {
            m_touch.insert(id, { m_clock.elapsed(), int(value) });
            m_sentFeedback.insert(id, int(value));
        }
        qreal f = value / 255.0;
        if (invert)
            f = 1.0 - f;
        const qreal wanted = min + (max - min) * f;
        if (m.value("pickup").toBool())
        {
            // pickup (a fader without a motor): it drives its target while
            // they agree; when something else moved the target (another
            // page, the screen) it must meet the target first. An A/B
            // playback fader not placed yet: its first value only tells
            // where it is (nothing to meet)
            const qreal current = faderValue(m);
            const qreal applied = m_applied.value(id, -1.0);
            const qreal previous = m_physical.value(id, -1.0);
            m_physical.insert(id, wanted);
            const bool inSync = applied >= 0.0 && qAbs(current - applied) < 0.01;
            const bool meets = qAbs(wanted - current) < 0.03 ||
                               (previous >= 0.0 && (previous - current) * (wanted - current) <= 0.0);
            const bool placing = target == QLatin1String("playbackFader") &&
                                 m_core->playbacks()->faderKnown(m.value("pbPage", -1).toInt(),
                                                                 m.value("slot").toInt()) == false;
            if (inSync == false && meets == false && placing == false)
            {
                // the fader moved away from what it last gave: a target
                // that shows that value again (paging back, the screen)
                // is not in sync with it any more
                m_applied.remove(id);
                return;
            }
            m_applied.insert(id, wanted);
        }
        applyFader(m, wanted);
        return;
    }

    qreal current = faderValue(m);
    qreal delta = 0;
    // the steps of the press or the turn (up is more)
    int clicks = 0;
    if (mode == "incremental")
    {
        // each press moves one step
        bool pressed = value > 0;
        bool was = m_pressed.value(id, false);
        m_pressed.insert(id, pressed);
        if (pressed == false || was)
            return;
        clicks = invert ? -1 : 1;
        delta = clicks * step;
    }
    else if (mode == "relative2c")
    {
        // relative encoders in two's complement (APC40 mkII): 1..63 up, 127..64 down
        int midi = midiValue(value);
        if (midi == 0)
            return;
        clicks = midi < 64 ? midi : midi - 128;
        if (invert)
            clicks = -clicks;
        delta = clicks * step / 5.0;
    }
    else
    {
        // relative encoders: 1..63 down, 65..127 up
        int midi = midiValue(value);
        if (midi == 64 || midi == 0)
            return;
        clicks = midi < 64 ? -(64 - midi) : midi - 64;
        if (invert)
            clicks = -clicks;
        delta = clicks * step / 5.0;
    }

    // the Live Time of a cue: 10 % longer or shorter a step, from where it is
    if (isLiveTimeTarget(target))
    {
        int page, slot;
        if (liveTimeSlot(m, &page, &slot))
            m_core->playbacks()->scaleLiveTime(page, slot, std::pow(1.1, clicks));
        return;
    }

    qreal next = current + delta;
    if (loop)
    {
        if (next > max)
            next = min;
        else if (next < min)
            next = max;
    }
    applyFader(m, qBound(min, next, max));
}

void ControlMapper::applyButton(const QVariantMap &m, bool pressed, bool select)
{
    QString target = m.value("target").toString();
    QString mode = m.value("mode").toString();
    ZoneManager *zones = m_core->zones();
    LiveMixer *mixer = m_core->mixer();
    Zone *zone = zones->zoneById(m.value("zoneId").toUInt());
    // (a deleted group is no group, not all of them)
    bool allZones = m.value("zoneId").toInt() == ALL_GROUPS;

    if (target.startsWith("playback"))
    {
        applyPlaybackButton(m, pressed);
        return;
    }
    // the show stop: the press and the release, whatever the mode (held a
    // second it is put or taken away)
    if (target == "showStop")
    {
        if (m_core->safety() != nullptr)
            m_core->safety()->holdShowStop(pressed);
        return;
    }
    // (Parte 2 · 5) the health pad, in any mode: «enterado», the problems
    // now are seen (the blinking stops); it never changes anything else
    if (target == "health")
    {
        if (pressed && m_core->health() != nullptr)
            m_core->health()->markSeen();
        return;
    }

    if (target == "shift")
    {
        settleShift();
        return;
    }
    // on the press, in any mode
    if (MessageSender::isMessage(target))
    {
        if (pressed)
            m_core->messages()->send(m);
        return;
    }
    if (target == "bankGroups" || target == "bankScenes")
    {
        if (pressed)
            nextBank(target == "bankGroups");
        return;
    }

    // (barra de pestañas · ola 2) «Ir a una pestaña»: on the press, in any
    // mode; Main.qml goes there or not (never a password). A page this
    // version doesn't have: nothing
    if (target == "appPage")
    {
        const QString page = m.value("pageId").toString();
        if (pressed && isPage(page))
            emit pageWanted(page);
        return;
    }
    // (ola 3) «Página del SHOW»: on the press, in any mode; that page, the
    // next or the previous one of the page the SHOW shows (no further than
    // the last or the first). Main.qml shows it or not (a dialog open)
    if (isShowPageTarget(target))
    {
        ShowSurface *surface = m_core->surface();
        if (pressed == false || surface == nullptr)
            return;
        const QString page = target == "showPage" ? m.value("showPageId").toString()
                           : surface->pageId(surface->currentPage() + (target == "showPageNext" ? 1 : -1));
        if (surface->pageIndex(page) >= 0)
            emit showPageWanted(page);
        return;
    }

    // momentary actions: on the press
    if (target == "stopAll" || target == "tap" || target == "one" || target == "beatgo" ||
        target == "groupRelease" || target == "groupNext" || target == "groupPrevious" ||
        target == "pressGo" || target == "pressStop" || target == "recoverStopped" || target == "fadeToBlack")
    {
        if (pressed == false)
            return;
        if (target == "stopAll")
            m_core->stopAll();
        // (what Stop all stopped: nothing when it can't any more; else, after
        // an unexpected close, what played then: Parte 2 · 2, w2a)
        else if (target == "recoverStopped")
        {
            if (m_core->liveResume() != nullptr)
                m_core->liveResume()->recallOrResume();
            else
                m_core->recall()->recall();
        }
        // (pressed again during it: Blackout at once)
        else if (target == "fadeToBlack")
            m_core->safety()->fadeToBlack(SafetyManager::fadeToBlackTime(m));
        else if (target == "tap")
            m_core->tapTempo();
        else if (target == "one")
            m_core->beatOne();
        else if (target == "beatgo")
            m_core->drive()->beatGo();
        // the mode of the scene buttons, as in the top bar (always GO or
        // Stop: pressing the one that is on keeps it)
        else if (target == "pressGo" || target == "pressStop")
            m_core->setPressMode(target == "pressGo" ? "go" : "stop");
        // (every group: what they played can be brought back)
        else if (target == "groupRelease")
            allZones ? m_core->releaseGroups() : (zone ? zone->stopAll() : void());
        else if (target == "groupNext")
            allZones ? zones->nextAll() : (zone ? zone->next() : void());
        else if (target == "groupPrevious")
            allZones ? zones->previousAll() : (zone ? zone->previous() : void());
        return;
    }

    // on/off actions: toggle, flash (while pressed), on, off
    bool state = buttonState(m) == 1;
    bool next = state;
    if (mode == "flash")
        next = pressed;
    else if (pressed == false)
        return;
    else if (mode == "on")
        next = true;
    else if (mode == "off")
        next = false;
    else
        next = !state;

    if (target == "scene" || target == "sceneIndex")
    {
        quint32 fid = functionOf(m);
        // a flash on the selected scene: the release stops the scene of
        // the press, even when another one was selected since
        if (mode == "flash" && onSelectedScene(m))
        {
            const int id = m.value("id").toInt();
            if (pressed)
                m_flashScene.insert(id, fid);
            else if (m_flashScene.contains(id))
                fid = m_flashScene.take(id);
            else
                return;
        }
        Function *f = m_core->doc()->function(fid);
        if (f == nullptr)
            return;
        // (held: Stop all doesn't keep it to bring it back)
        if (mode == "flash" && pressed)
        {
            m_flashPressed[fid]++;
        }
        else if (mode == "flash")
        {
            auto held = m_flashPressed.find(fid);
            if (held != m_flashPressed.end() && --held.value() <= 0)
                m_flashPressed.erase(held);
        }
        // a press selects it (a group selects the scenes it starts too); an
        // action of a cue doesn't: nobody pressed it
        if (select && pressed && mode != "off")
            zones->selectScene(fid);
        Zone *owner = zoneOwning(fid);
        if (owner != nullptr)
        {
            // toggle uses the group, which knows the scenes that start paused
            // (the actions of the cues are only on or off)
            if (mode == "toggle")
                owner->trigger(fid);
            else if (next && owner->isActive(fid) == false)
                owner->start(fid, select);
            else if (next == false && owner->isActive(fid))
                owner->stop(fid);
        }
        else if (mode == "toggle")
        {
            // in the mode of the buttons (GO or Stop): start, stop, or a
            // beat of its own rhythm
            const bool running = f->isRunning();
            const SceneTaps::Outcome outcome = SceneTaps::press(f, running);
            if (outcome == SceneTaps::StartIt || (outcome == SceneTaps::ToggleIt && next && running == false))
                f->start(m_core->doc()->masterTimer(), FunctionParent::master());
            else if ((outcome == SceneTaps::StopIt || (outcome == SceneTaps::ToggleIt && next == false && running)) &&
                     heldByFader(fid) == false)
                f->stop(FunctionParent::master());
        }
        else if (next && f->isRunning() == false)
        {
            f->start(m_core->doc()->masterTimer(), FunctionParent::master());
        }
        else if (next == false && f->isRunning() && heldByFader(fid) == false)
        {
            f->stop(FunctionParent::master());
        }
    }
    else if (target == "blackout")
    {
        m_core->setBlackout(next);
    }
    else if (target == "armEffects")
    {
        // (refused when nothing is protected or Blackout is on: it says so.
        // A flash arms while it is held)
        if (next)
            m_core->safety()->arm();
        else
            m_core->safety()->disarm(QStringLiteral("hand"));
    }
    else if (target == "palette")
    {
        m_core->palettes()->setLive(m.value("paletteId").toInt(), m.value("groupId", -1).toInt(), next,
                                    m.value(next ? "fadeIn" : "fadeOut").toInt());
    }
    else if (target == "pauseAll")
    {
        zones->setPaused(next);
    }
    else if (target == "dmxInput")
    {
        m_core->dmxInputs()->setOn(next);
    }
    else if (target.startsWith("mixer"))
    {
        static const QHash<QString, QString> keys = {
            { "mixerFull", "full" }, { "mixerBlackout", "blackout" }, { "mixerFlash", "flash" },
            { "mixerFlashExclusive", "flashExclusive" }, { "mixerFullExclusive", "fullExclusive" },
            { "mixerStrobe", "strobe" } };
        const int mixerId = m.value("mixerId").toInt();
        const QString key = keys.value(target);
        // (Parte 2 · 2, w2fix: held in its «flash» mode it lasts while held:
        // the live snapshot never keeps it on)
        if (mode == "flash")
        {
            const QPair<int, QString> held(mixerId, key);
            if (pressed)
            {
                m_mixerFlashes[held]++;
            }
            else
            {
                auto it = m_mixerFlashes.find(held);
                if (it != m_mixerFlashes.end() && --it.value() <= 0)
                    m_mixerFlashes.erase(it);
            }
        }
        mixer->set(mixerId, key, next);
    }
}

QSet<QPair<int, QString>> ControlMapper::heldMixerKeys() const
{
    QSet<QPair<int, QString>> keys;
    for (auto it = m_mixerFlashes.cbegin(); it != m_mixerFlashes.cend(); ++it)
        keys.insert(it.key());
    return keys;
}

void ControlMapper::applyPlaybackButton(const QVariantMap &m, bool pressed)
{
    PlaybackManager *pb = m_core->playbacks();
    const QString target = m.value("target").toString();
    const int pbPage = m.value("pbPage", -1).toInt();
    const int slot = m.value("slot").toInt();
    // (a SHOW button on a cue of a cuelist: that cue, wherever it went)
    const int cue = cueIndexOf(m);
    // a function drives that function wherever it is (SHOW "GO of a cuelist")
    const int fid = isFunctionTarget(target) ? m.value("functionId", -1).toInt() : -1;

    if (target == "playbackFlash")
    {
        // on/off: flash (while pressed), toggle, on, off. (Held by a press,
        // not lit: during its decay a press holds it again)
        const QString mode = m.value("mode").toString();
        const QVariantMap info = fid >= 0 ? pb->functionStatus(fid) : pb->slotInfo(pbPage, slot);
        const bool flashing = info.value("flashHeld").toBool();
        bool down = flashing;
        if (mode == "flash")
            down = pressed;
        else if (pressed == false)
            return;
        else if (mode == "on")
            down = true;
        else if (mode == "off")
            down = false;
        else
            down = !flashing;
        // (a press that changes nothing doesn't hold it once more)
        if (mode != "flash" && down == flashing)
            return;
        if (fid >= 0)
            pb->flashFunction(fid, down);
        else
            pb->flash(pbPage, slot, down);
        return;
    }

    // the rest are momentary: on the press
    if (pressed == false)
        return;
    if (target == "playbackGo")
        fid >= 0 ? pb->goFunction(fid) : pb->go(pbPage, slot);
    else if (target == "playbackBack")
        fid >= 0 ? pb->backFunction(fid) : pb->back(pbPage, slot);
    else if (target == "playbackPauseBack")
        fid >= 0 ? pb->pauseBackFunction(fid) : pb->pauseBack(pbPage, slot);
    else if (target == "playbackRelease")
        fid >= 0 ? pb->releaseFunction(fid) : pb->release(pbPage, slot);
    else if (target == "playbackGoTo")
        fid >= 0 ? pb->goToFunction(fid, cue) : pb->goTo(pbPage, slot, cue);
    else if (target == "playbackSelect")
        pb->select(pbPage, slot);
    else if (target == "playbackMainGo")
        pb->mainGo();
    else if (target == "playbackMainBack")
        pb->mainBack();
    else if (target == "playbackPage")
    {
        // (no such page: nothing)
        const int page = pb->resolvePage(pbPage);
        if (page >= 0)
            pb->setCurrentPage(page);
    }
    else if (target == "playbackPageNext")
        pb->nextPage();
    else if (target == "playbackPagePrevious")
        pb->previousPage();
    else if (target == "playbackReleaseAll")
        pb->releaseAll();
}

static QVariantMap mixerState(LiveMixer *mixer, int id)
{
    for (const QVariant &v : mixer->mixers())
        if (v.toMap().value("id").toInt() == id)
            return v.toMap();
    return QVariantMap();
}

int ControlMapper::buttonState(const QVariantMap &m) const
{
    QString target = m.value("target").toString();
    if (target.startsWith("playback"))
        return playbackState(m);
    if (target == "scene" || target == "sceneIndex")
    {
        quint32 fid = functionOf(m);
        Function *f = m_core->doc()->function(fid);
        if (f == nullptr)
            return -1;
        Zone *owner = zoneOwning(fid);
        bool active = owner != nullptr ? owner->isActive(fid) : f->isRunning();
        if (active && (f->isPaused() || (owner != nullptr && owner->isWaiting(fid))))
            return 2;
        return active ? 1 : 0;
    }
    if (target == "palette")
        return m_core->palettes()->isLive(m.value("paletteId").toInt(), m.value("groupId", -1).toInt()) ? 1 : 0;
    if (target == "blackout")
        return m_core->blackout() ? 1 : 0;
    // the show TAP beats at its tempo (half of each beat: the LEDs are sent
    // every 100 ms)
    if (target == "tap")
    {
        const qreal beat = m_core->doc()->masterTimer()->beatPosition();
        return beat - std::floor(beat) < 0.5 ? 1 : 0;
    }
    if (target == "armEffects")
        return m_core->safety() != nullptr && m_core->safety()->armed() ? 1 : 0;
    // (held: the "paused" LED, blinking)
    if (target == "showStop")
        return m_core->safety() == nullptr ? 0 : m_core->safety()->holding() ? 2 : m_core->safety()->showStop() ? 1 : 0;
    // (lit while what Stop all stopped can be brought back, and while what
    // played before an unexpected close can (Parte 2 · 2, w2a); while the
    // fade to black runs)
    if (target == "recoverStopped")
        return (m_core->recall() != nullptr && m_core->recall()->available()) ||
               (m_core->liveResume() != nullptr && m_core->liveResume()->offered()) ? 1 : 0;
    if (target == "fadeToBlack")
        return m_core->safety() != nullptr && m_core->safety()->fadingToBlack() ? 1 : 0;
    // (Parte 2 · 5) the health pilot: 0 all well, 1 an error not seen, 2
    // only warnings, 3 errors all seen
    if (target == "health")
        return m_core->health() != nullptr ? m_core->health()->padState() : 0;
    if (target == "pressGo" || target == "pressStop")
        return m_core->pressMode() == (target == "pressGo" ? "go" : "stop") ? 1 : 0;
    // (barra de pestañas · ola 2) on while its page is on screen; dark: a
    // page this version doesn't have
    if (target == "appPage")
    {
        const QString page = m.value("pageId").toString();
        if (isPage(page) == false)
            return -1;
        // (ola 3) «Show» is the SHOW on a page not fixed on the tab bar, as
        // its tab: dark while it shows one fixed there (pressing it goes)
        const ShowSurface *surface = m_core->surface();
        if (page == QLatin1String("show") && surface != nullptr && surface->isPinned(surface->pageId(surface->currentPage())))
            return 0;
        return page == m_shownPage ? 1 : 0;
    }
    // (ola 3) a page of the SHOW: on while the SHOW shows it on the desk
    // (also the kiosk); dark: a page deleted. The next or the previous one:
    // on while there is one
    if (isShowPageTarget(target))
    {
        const ShowSurface *surface = m_core->surface();
        if (surface == nullptr)
            return -1;
        const int now = surface->currentPage();
        if (target == "showPageNext")
            return now + 1 < surface->pageCount() ? 1 : 0;
        if (target == "showPagePrevious")
            return now > 0 && now - 1 < surface->pageCount() ? 1 : 0;
        const int index = surface->pageIndex(m.value("showPageId").toString());
        return index < 0 ? -1 : index == now && m_shownPage == QLatin1String("show") ? 1 : 0;
    }
    // (bancos) on while held; on past the first bank
    if (target == "shift")
        return m_shift ? 1 : 0;
    if (target == "bankGroups" || target == "bankScenes")
        return bankNow(target == "bankGroups") > 0 ? 1 : 0;
    if (target == "pauseAll")
        return m_core->zones()->paused() ? 1 : 0;
    // (dark: the show has none)
    if (target == "dmxInput")
        return m_core->dmxInputs()->any() == false ? -1 : m_core->dmxInputs()->on() ? 1 : 0;
    if (target.startsWith("mixer"))
    {
        QVariantMap s = mixerState(m_core->mixer(), m.value("mixerId").toInt());
        static const QHash<QString, QString> keys = {
            { "mixerFull", "full" }, { "mixerBlackout", "blackout" }, { "mixerFlash", "flash" },
            { "mixerFlashExclusive", "flashExclusive" }, { "mixerFullExclusive", "fullExclusive" },
            { "mixerStrobe", "strobe" } };
        return s.value(keys.value(target)).toBool() ? 1 : 0;
    }
    if (target == "groupRelease" || target == "groupNext" || target == "groupPrevious")
    {
        Zone *zone = m_core->zones()->zoneById(m.value("zoneId").toUInt());
        return zone != nullptr && zone->activeCount() > 0 ? 1 : 0;
    }
    return 0;
}

int ControlMapper::playbackState(const QVariantMap &m) const
{
    PlaybackManager *pb = m_core->playbacks();
    const QString target = m.value("target").toString();

    // the pages (paging changes what page -1 is: the LEDs follow on the next tick)
    if (target == "playbackPage")
    {
        const int page = pb->resolvePage(m.value("pbPage").toInt());
        return page < 0 ? -1 : (page == pb->currentPage() ? 1 : 0);
    }
    if (target == "playbackPageNext")
        return pb->currentPage() < pb->pageCount() - 1 ? 1 : 0;
    if (target == "playbackPagePrevious")
        return pb->currentPage() > 0 ? 1 : 0;
    if (target == "playbackReleaseAll")
    {
        // something to release: a playback that plays, or any cuelist
        for (int page = 0; page < pb->pageCount(); page++)
            for (int slot = 0; slot < PlaybackManager::maxSlots(); slot++)
                if (pb->state(page, slot) >= 1)
                    return 1;
        for (Function *f : m_core->doc()->functionsByType(Function::CuelistType))
            if (f->stopped() == false)
                return 1;
        return 0;
    }
    if (isSlotTarget(target) == false && target != "playbackMainGo" && target != "playbackMainBack")
        return 0;

    // the slot of the mapping, the selected one (Main GO / Back), or a function
    int pbPage = m.value("pbPage", -1).toInt();
    int slot = m.value("slot").toInt();
    if (target == "playbackMainGo" || target == "playbackMainBack")
    {
        const QVariantMap selected = pb->selected();
        if (selected.isEmpty())
            return -1;
        pbPage = selected.value("page").toInt();
        slot = selected.value("slot").toInt();
    }
    const int fid = isFunctionTarget(target) ? m.value("functionId", -1).toInt() : -1;
    const QVariantMap status = fid >= 0 ? pb->functionStatus(fid) : QVariantMap();

    // -1 empty, 0 loaded, 1 on, 2 fading or waiting, 3 paused
    const int state = fid >= 0 ? status.value("state").toInt() : pb->state(pbPage, slot);
    if (state < 0)
        return -1;
    const bool running = state >= 1;
    auto currentCue = [&]() { return fid >= 0 ? status.value("cue").toInt() : pb->currentCue(pbPage, slot); };

    if (target == "playbackGo" || target == "playbackMainGo")
        return state == 3 ? 2 : state;
    if (target == "playbackBack" || target == "playbackMainBack")
        return running && currentCue() > 0 ? 1 : 0;
    if (target == "playbackPauseBack")
        return state == 3 ? 2 : (running ? 1 : 0);
    if (target == "playbackRelease")
        return running ? (state == 2 ? 2 : 1) : 0;
    if (target == "playbackFlash")
        return (fid >= 0 ? status.value("flashing").toBool() : pb->isFlashing(pbPage, slot)) ? 1 : 0;
    if (target == "playbackSelect")
        return pb->isSelected(pbPage, slot) ? 1 : 0;
    if (target == "playbackGoTo")
    {
        // on: the cue it plays, paused: the one the next GO plays, off: the
        // other cues, dark: no such cue (or not a cuelist)
        const int index = cueIndexOf(m);
        const int count = fid >= 0 ? status.value("cueCount").toInt() : pb->cueCount(pbPage, slot);
        if (index < 0 || index >= count)
            return -1;
        if (running && index == currentCue())
            return 1;
        const int next = fid >= 0 ? status.value("next").toInt() : pb->nextCue(pbPage, slot);
        return index == next ? 2 : 0;
    }
    // (the fader has no LED state)
    return 0;
}

bool ControlMapper::liveTimeSlot(const QVariantMap &m, int *page, int *slot) const
{
    if (m.value("target").toString() == "playbackSelectedLiveTime")
    {
        const QVariantMap selected = m_core->playbacks()->selected();
        if (selected.isEmpty())
            return false;
        *page = selected.value("page").toInt();
        *slot = selected.value("slot").toInt();
        return true;
    }
    *page = m.value("pbPage", -1).toInt();
    *slot = m.value("slot").toInt();
    return true;
}

qreal ControlMapper::faderValue(const QVariantMap &m) const
{
    QString target = m.value("target").toString();
    Zone *zone = m_core->zones()->zoneById(m.value("zoneId").toUInt());
    // (the selected scene: whichever it is now)
    quint32 fid = functionOf(m);

    if (target == "grandMaster")
        return m_core->grandMaster() / 255.0;
    if (target == "groupMaster")
        return zone != nullptr ? zone->master() : 0.0;
    // (of what it plays; nothing: x1, in the middle)
    if (target == "groupSpeed")
    {
        const QList<quint32> playing = zone != nullptr ? zone->activeFunctions() : QList<quint32>();
        return playing.isEmpty() ? 0.5 : (std::log10(zone->speed(playing.first())) + 1.0) / 2.0;
    }
    if (target == "sceneDimmer" || target == "sceneSpeed")
    {
        Zone *owner = zoneOwning(fid);
        if (owner == nullptr)
        {
            // a scene in no group: its live speed, as the SHOW faders give it
            const Function *f = m_core->doc()->function(fid);
            if (target == "sceneDimmer" || f == nullptr)
                return target == "sceneDimmer" ? 1.0 : 0.5;
            return qBound(0.0, (std::log10(f->speedFactor()) + 1.0) / 2.0, 1.0);
        }
        QVariantMap opts = owner->options(fid);
        if (target == "sceneDimmer")
            return opts.value("dimmer", 1.0).toDouble();
        // speed x0.1 .. x10 on a logarithmic fader, x1 in the middle (the
        // speed it plays at: that of a SHOW fader on this run, if any)
        return (std::log10(owner->speed(fid)) + 1.0) / 2.0;
    }
    if (target == "sceneSize" || target == "scenePhase")
        return m_core->surface()->level({ { "target", target }, { "functionId", fid } });
    if (target == "bpm")
        return (m_core->bpm() - 20) / 280.0;
    if (target == "playbackFader")
        return m_core->playbacks()->level(m.value("pbPage", -1).toInt(), m.value("slot").toInt());
    // x0.1 .. x10 on a logarithmic fader, x1 in the middle
    if (target == "cueSpeed")
        return qBound(0.0, (std::log10(m_core->playbacks()->cueSpeed()) + 1.0) / 2.0, 1.0);
    if (isLiveTimeTarget(target))
    {
        // the time the cue started with in the middle (also when no cue fades)
        int page, slot;
        if (liveTimeSlot(m, &page, &slot) == false)
            return 0.5;
        const qreal scale = m_core->playbacks()->slotInfo(page, slot).value("liveScale", 1.0).toDouble();
        return scale > 0 ? qBound(0.0, (std::log10(scale) + 1.0) / 2.0, 1.0) : 0.5;
    }
    if (target == "surfaceFader")
    {
        QVariantMap item = surfaceFaderItem(m);
        return item.isEmpty() ? 0.0 : m_core->surface()->level(item);
    }
    if (target.startsWith("mixer"))
    {
        QVariantMap s = mixerState(m_core->mixer(), m.value("mixerId").toInt());
        if (target == "mixerDimmer")
            return s.value("dimmer", 1.0).toDouble();
        if (target == "mixerHue")
            return s.value("hue").toDouble();
        if (target == "mixerSaturation")
            return s.value("saturation", 1.0).toDouble();
        if (target == "mixerStrobeHz")
            return (s.value("strobeHz", 8.0).toDouble() - 0.5) / 19.5;
    }
    return 0.0;
}

void ControlMapper::applyFader(const QVariantMap &m, qreal value)
{
    value = qBound(0.0, value, 1.0);
    QString target = m.value("target").toString();
    Zone *zone = m_core->zones()->zoneById(m.value("zoneId").toUInt());
    quint32 fid = functionOf(m);
    int mixerId = m.value("mixerId").toInt();

    if (target == "grandMaster")
        m_core->setGrandMaster(qRound(value * 255));
    else if (target == "groupMaster" && zone != nullptr)
        zone->setMaster(value);
    else if (target == "groupSpeed" && zone != nullptr)
    {
        for (quint32 playing : zone->activeFunctions())
            zone->setOption(playing, "speed", std::pow(10.0, value * 2.0 - 1.0));
    }
    else if (target == "sceneDimmer" || target == "sceneSpeed")
    {
        if (Zone *owner = zoneOwning(fid))
        {
            if (target == "sceneDimmer")
                owner->setOption(fid, "dimmer", value);
            else
                owner->setOption(fid, "speed", std::pow(10.0, value * 2.0 - 1.0));
        }
        // a scene in no group: its live speed (not saved, as from the SHOW)
        else if (target == "sceneSpeed")
        {
            if (Function *f = m_core->doc()->function(fid))
            {
                f->setSpeedFactor(std::pow(10.0, value * 2.0 - 1.0));
                // (the SHOW faders on it follow: a speed has no signal)
                m_core->surface()->refresh();
            }
        }
    }
    else if (target == "sceneSize" || target == "scenePhase")
        m_core->surface()->setLevel({ { "target", target }, { "functionId", fid } }, value);
    else if (target == "bpm")
        m_core->setBpm(qRound(20 + value * 280));
    else if (target == "playbackFader")
        m_core->playbacks()->setLevel(m.value("pbPage", -1).toInt(), m.value("slot").toInt(), value);
    else if (target == "cueSpeed")
        m_core->playbacks()->setCueSpeed(std::pow(10.0, value * 2.0 - 1.0));
    else if (isLiveTimeTarget(target))
    {
        // the time the cue started with in the middle, x0.1 .. x10 of it
        int page, slot;
        if (liveTimeSlot(m, &page, &slot))
        {
            PlaybackManager *pb = m_core->playbacks();
            const int base = pb->slotInfo(page, slot).value("fadeBase").toInt();
            pb->setLiveTime(page, slot, qRound(base * std::pow(10.0, value * 2.0 - 1.0)));
        }
    }
    else if (target == "mixerDimmer")
        m_core->mixer()->set(mixerId, "dimmer", value);
    else if (target == "mixerHue")
        m_core->mixer()->set(mixerId, "hue", value);
    else if (target == "mixerSaturation")
        m_core->mixer()->set(mixerId, "saturation", value);
    else if (target == "mixerStrobeHz")
        m_core->mixer()->set(mixerId, "strobeHz", 0.5 + value * 19.5);
    else if (target == "surfaceFader")
    {
        QVariantMap item = surfaceFaderItem(m);
        if (item.isEmpty() == false)
            m_core->surface()->setLevel(item, value);
    }
}

/*********************************************************************
 * Feedback
 *********************************************************************/

bool ControlMapper::isRgbPad(const QVariantMap &m)
{
    // a note on MIDI channel 1: the pads 0-63 of the APC mini mk2, the clip
    // grid (0-39) and the scene buttons (82-86) of the APC40 mkII. The notes
    // of the SMC-PAD are all pads, on any channel
    const quint32 channel = m.value("channel").toUInt();
    const int code = int(channel & 0x0FFF);
    if (m.value("source").toString() != "midi" || code < 128 || code > 255)
        return false;
    const int note = code - 128;
    const QString controller = m.value("controller").toString();
    if (controller == "smcpad")
        return true;
    if ((channel >> 12) != 0)
        return false;
    if (controller == "apcmini2")
        return note <= 63;
    if (controller == "apc40mk2")
        return note <= 39 || (note >= 82 && note <= 86);
    return false;
}

/** An RGB pad of the APC40 mkII: MIDI channel 1 sets its colour, the others
 *  a second colour it pulses or blinks to */
static bool isApc40Pad(const QVariantMap &m)
{
    return m.value("controller").toString() == "apc40mk2" && ControlMapper::isRgbPad(m);
}

int ControlMapper::defaultLedChannel(const QVariantMap &mapping, const QString &state)
{
    // the RGB pads, where the MIDI channel of a state is how it lights. The
    // APC mini mk2: its brightness (1 dim, 7 full, 10 pulsing); the APC40
    // mkII: solid on the channel of the control (1), 10 pulsing
    if (isRgbPad(mapping) == false)
        return 0;
    const bool apc40 = mapping.value("controller").toString() == "apc40mk2";
    // (Parte 2 · 5, w5pad) the health pilot's pad made by hand lights as one
    // learnt from the pilot: «Error nuevo» blinking (14, both controllers);
    // «Error visto», the calm one, solid as any «on» (w5fix), never the
    // pulsing of a scene's fade
    if (mapping.value("target").toString() == QLatin1String("health") &&
        (state == QLatin1String("on") || state == QLatin1String("fade")))
        return state == QLatin1String("on") ? 14 : apc40 ? 0 : 7;
    if (apc40)
        return state == "fade" ? 10 : 0;
    return state == "on" ? 7 : state == "fade" ? 10 : 1;
}

int ControlMapper::ledValue(const QVariantMap &mapping, const QString &state)
{
    // (Parte 2 · 5, w5pad) «Error visto» of the health pad without a colour
    // of its own: the colour of «Error nuevo» (picked later too)
    if (state == QLatin1String("fade") && mapping.value("target").toString() == QLatin1String("health") &&
        mapping.value("fadeValue", -1).toInt() < 0)
        return mapping.value("onValue").toInt();
    return mapping.value(state + "Value").toInt();
}

QList<QPair<quint32, int>> ControlMapper::ledMessages(const QVariantMap &m, int value, quint32 channel,
                                                      int stateChannel, int previous)
{
    if (isApc40Pad(m) == false)
        return { { channel, value } };

    const quint32 note = channel & 0x0FFF;
    auto on = [note](int midiChannel) { return (quint32(midiChannel - 1) << 12) | note; };
    // pulsing or blinking: from dark (channel 1) to the colour
    if (stateChannel > 1)
        return { { on(1), 0 }, { on(stateChannel), value } };

    // solid: the colour also as the second colour of every other way the
    // mapping lights (and of the one it lit with last), then on channel 1. A
    // pulse or a blink of an earlier state stops, whatever the pad does with
    // a colour on channel 1 while it blinks
    QList<int> others;
    for (const QString &key : { QStringLiteral("on"), QStringLiteral("off"), QStringLiteral("paused"),
                                QStringLiteral("fade") })
    {
        // (the fades only on a scene with a colour of its own for them;
        // Parte 2 · 5: the fourth state of the health pad too, w5pad: always,
        // with the colour of «Error nuevo» when it has none of its own)
        const QString target = m.value("target").toString();
        if (key == "fade" && (hasFourthState(target) == false ||
                              (target != QLatin1String("health") && m.value("fadeValue", -1).toInt() < 0)))
            continue;
        int c = m.value(key + "Channel").toInt();
        if (c == 0)
            c = defaultLedChannel(m, key);
        others.append(c);
    }
    others.append(previous);
    QList<QPair<quint32, int>> messages;
    QSet<int> sent;
    for (int c : std::as_const(others))
    {
        if (c > 1 && c <= 16 && sent.contains(c) == false)
        {
            sent.insert(c);
            messages.append({ on(c), value });
        }
    }
    messages.append({ on(1), value });
    return messages;
}

bool ControlMapper::isFadeTarget(const QString &target)
{
    return target == "scene" || target == "sceneIndex";
}

bool ControlMapper::hasFourthState(const QString &target)
{
    // the fades of a scene (with a colour of its own for them), «Error visto»
    // of the health pad (Parte 2 · 5)
    return isFadeTarget(target) || target == "health";
}

QVariantList ControlMapper::ledStates(const QString &target) const
{
    auto state = [](const QString &key, const QString &name, bool optional = false) {
        return QVariantMap({ { "key", key }, { "name", name }, { "optional", optional } });
    };
    // (Parte 2 · 5: the health pad has four states of its own; its fourth
    // always has its colour)
    if (target == "health")
        return QVariantList({ state("on", tr("New error")), state("off", tr("All well")),
                              state("paused", tr("Warning")), state("fade", tr("Error seen")) });
    // (barra de pestañas · ola 2) a tab: on screen or not
    if (target == "appPage" || target == "showPage")
        return QVariantList({ state("on", tr("On screen")), state("off", tr("Another page")) });
    QVariantList states({ state("on", tr("On")), state("off", tr("Off")), state("paused", tr("Paused")) });
    // (a scene: a colour of its own while it fades, switched on or not)
    if (isFadeTarget(target))
        states.append(state("fade", tr("Fading"), true));
    return states;
}

qint64 ControlMapper::fadeTimeMs(const Function *f, uint fade, bool out) const
{
    if (fade == Function::infiniteSpeed() || (fade == 0 && f->hasAttributeTimes() == false))
        return 0;
    // a scene reads its fades in its own tempo, the others in that of the run
    const bool beats = qobject_cast<const Scene *>(f) != nullptr ? f->tempoType() == Function::Beats
                                                                  : f->overrideTempoType() == Function::Beats;
    qint64 ms = beats ? Function::beatsToTime(fade, m_core->doc()->masterTimer()->beatTimeDuration()) : fade;
    ms = f->attributeLength(uint(qMin(ms, qint64(UINT_MAX))), out);
    // a staggered scene: its last fixture starts later
    if (const Scene *scene = qobject_cast<const Scene *>(f))
        ms += qint64(scene->stagger()) * qMax(0, int(scene->fixtures().count()) - 1);
    return ms;
}

bool ControlMapper::fadingIn(const Function *f) const
{
    if (f->stopped() || f->isPaused())
        return false;
    // a cuelist: the fades of the cue it plays
    if (const Cuelist *cuelist = qobject_cast<const Cuelist *>(f))
        return cuelist->isRunning() && cuelist->status().fading;
    // the fade in of this run (the crossfade of its group), else its own
    const uint fade = f->overrideFadeInSpeed() == Function::defaultSpeed() ? f->fadeInSpeed() : f->overrideFadeInSpeed();
    return qint64(f->elapsed()) < fadeTimeMs(f, fade, false);
}

qint64 ControlMapper::fadeOutMs(const Function *f) const
{
    // (the fade out of its last run: start() keeps it after the stop)
    const uint fade = f->overrideFadeOutSpeed() == Function::defaultSpeed() ? f->fadeOutSpeed() : f->overrideFadeOutSpeed();
    return fadeTimeMs(f, fade, true);
}

void ControlMapper::trackFades()
{
    // only the scenes of the mappings with a colour for the fades: each one
    // once, and what is not watched any more is forgotten
    const qint64 now = m_clock.elapsed();
    QHash<quint32, bool> sceneOn;
    QHash<quint32, qint64> fadeOutUntil;
    for (const QVariantMap &stored : std::as_const(m_mappings))
    {
        const QVariantMap m = banked(stored);
        if (isFadeTarget(m.value("target").toString()) == false || m.value("fadeValue", -1).toInt() < 0 ||
            m.value("feedback").toBool() == false)
            continue;
        const quint32 fid = functionOf(m);
        const Function *f = m_core->doc()->function(fid);
        if (f == nullptr || sceneOn.contains(fid))
            continue;
        const bool on = buttonState(m) >= 1;
        sceneOn.insert(fid, on);
        // it stopped since the last tick: it fades out for its fade out time
        if (m_sceneOn.value(fid, false) && on == false)
        {
            const qint64 ms = fadeOutMs(f);
            if (ms > 0)
                fadeOutUntil.insert(fid, now + ms);
        }
        // still fading out (a scene started again is on at once)
        else if (on == false && m_fadeOutUntil.value(fid, 0) > now)
        {
            fadeOutUntil.insert(fid, m_fadeOutUntil.value(fid));
        }
    }
    m_sceneOn = sceneOn;
    m_fadeOutUntil = fadeOutUntil;
}

int ControlMapper::ledState(const QVariantMap &m) const
{
    // (the colours of the SHOW) Stop all, tap, On the 1 and BeatGO: a
    // pad with the colour of their button lights full while it is held
    // (its colour dim the rest of the time)
    if (m.value("ledFrom").toString().isEmpty() == false && heldLights(m.value("target").toString()) &&
        m_pressed.value(m.value("id").toInt(), false))
        return 1;
    const int state = buttonState(m);
    // (Parte 2 · 5) the health pad gives its fourth state itself (not a
    // fade). Without a colour of its own: on an RGB pad, that of «Error
    // nuevo», solid (w5pad: ledValue, defaultLedChannel); on any other
    // button, where blinking is a value of its own, shown as on
    if (m.value("target").toString() == QLatin1String("health"))
        return state == 3 && m.value("fadeValue", -1).toInt() < 0 && isRgbPad(m) == false ? 1 : state;
    if (isFadeTarget(m.value("target").toString()) == false || m.value("fadeValue", -1).toInt() < 0)
        return state;
    // (paused and waiting win over the fade)
    const quint32 fid = functionOf(m);
    if (state == 1)
    {
        const Function *f = m_core->doc()->function(fid);
        return f != nullptr && fadingIn(f) ? 3 : 1;
    }
    if (state == 0 && m_fadeOutUntil.value(fid, 0) > m_clock.elapsed())
        return 3;
    return state;
}

void ControlMapper::feedbackOf(const QVariantMap &stored, int &value, quint32 &channel, int &stateChannel) const
{
    const QVariantMap m = banked(stored);
    // what it shows: the state of a button (with the MIDI channel of the
    // state, 0 for the one of the control), the position of a fader
    value = 0;
    stateChannel = 0;
    if (isButton(m.value("target").toString()))
    {
        int state = ledState(m);
        QString key = state == 1 ? "on" : state == 2 ? "paused" : state == 3 ? "fade" : "off";
        // no scene there: the LED is off
        int midi = state < 0 ? 0 : ledValue(m, key);
        if (state >= 0)
        {
            stateChannel = qBound(0, m.value(key + "Channel").toInt(), 16);
            if (stateChannel == 0)
                stateChannel = defaultLedChannel(m, key);
        }
        value = dmxFromMidi(midi);
    }
    else
    {
        // (From above To: inverted, as the fader drives it)
        qreal min, max;
        bool invert;
        rangeOf(m, min, max, invert);
        qreal f = max > min ? (faderValue(m) - min) / (max - min) : 0.0;
        if (invert)
            f = 1.0 - f;
        value = qRound(qBound(0.0, f, 1.0) * 255);
    }

    // the MIDI channel is in the top bits of the QLC+ channel
    channel = m.value("channel").toUInt();
    if (m.value("source").toString() == "midi" && stateChannel > 0)
        channel = (quint32(stateChannel - 1) << 12) | (channel & 0x0FFF);
}

QList<QPair<quint32, int>> ControlMapper::feedbackMessages(const QVariantMap &m) const
{
    int value = 0;
    int stateChannel = 0;
    quint32 channel = 0;
    feedbackOf(m, value, channel, stateChannel);
    return ledMessages(m, value, channel, stateChannel, m_animatedLed.value(m.value("id").toInt()));
}

bool ControlMapper::motorStays(int id, int value, qint64 now)
{
    // a fader the hand moved: nothing while it moves (it shows the value it
    // gave already); once it is still, it stays where the hand left it if
    // its target is there too
    const auto touch = m_touch.find(id);
    if (touch == m_touch.end())
        return false;
    if (now - touch->at < MOTOR_HOLD_MS)
        return true;
    const bool there = qAbs(value - touch->value) <= MOTOR_SLACK;
    m_touch.erase(touch);
    if (there)
        m_sentFeedback.insert(id, value);
    return there;
}

void ControlMapper::slotFeedback()
{
    // (a Shift mapping deleted while it was held)
    settleShift();
    // (the colours of the SHOW) the LEDs linked to a playback take its
    // colour now: another colour, another function, another page
    if (syncLinkedLeds(true))
        emit mappingsChanged();
    // (the scenes that stopped since the last tick start their fade out)
    trackFades();
    const qint64 now = m_clock.elapsed();
    // (the devices from their patches, once for the tick, when something is sent)
    QList<QVariantMap> devices;
    bool devicesRead = false;
    for (const QVariantMap &m : std::as_const(m_mappings))
        sendFeedback(m, now, devices, devicesRead);
    // an SMC-PAD that nothing lights any more has its own colours
    for (auto it = m_padLights.cbegin(); it != m_padLights.cend(); ++it)
    {
        const bool used = std::any_of(m_mappings.cbegin(), m_mappings.cend(), [&it](const QVariantMap &m) {
            const QString device = m.value("device").toString();
            return m.value("source") == "midi" && m.value("feedback").toBool() &&
                   (device.isEmpty() || device == it.key()) && (m.value("channel").toUInt() & 0x0FFF) >= 128;
        });
        if (used == false)
            it.value()->clear();
    }
}

void ControlMapper::sendFeedback(const QVariantMap &m, qint64 now, QList<QVariantMap> &devices, bool &devicesRead)
{
    QString source = m.value("source").toString();
    if (m.value("feedback").toBool() == false || (source != "midi" && source != "osc"))
        return;
    // (bancos: a control with a mapping for Shift shows what it does now)
    if (m.value("shift").toBool() ? m_shift == false : m_shift && m_shifted.contains(controlOf(m)))
        return;

    int value = 0;
    int stateChannel = 0;
    quint32 channel = 0;
    feedbackOf(m, value, channel, stateChannel);

    int id = m.value("id").toInt();
    int sent = value | (stateChannel << 16);
    if (motorStays(id, value, now))
        return;
    if (m_sentFeedback.value(id, -1) == sent)
        return;
    m_sentFeedback.insert(id, sent);

    // (one message, two or more on an RGB pad of the APC40 mkII)
    if (devicesRead == false)
    {
        devices = enabledDevices();
        devicesRead = true;
    }
    for (const auto &message : ledMessages(m, value, channel, stateChannel, m_animatedLed.value(id)))
        sendToDevices(m, message.first, message.second, QString(), &devices);
    // the way it pulses or blinks now, which a solid colour stops later
    if (stateChannel > 1 && isApc40Pad(m))
        m_animatedLed.insert(id, stateChannel);
    else
        m_animatedLed.remove(id);
}

void ControlMapper::sendToDevices(const QVariantMap &m, quint32 channel, int value, const QString &onlyDevice,
                                  const QList<QVariantMap> *enabled)
{
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    QString source = m.value("source").toString();

    // to its device, or to every device of its kind. (Parte 2 · 4: the
    // devices enabled, from their patches, never the lines of every plugin
    // for each message; nothing to one that waits for its port or whose LEDs
    // wait for theirs: no Monitor line either)
    QString device = m.value("device").toString();
    const QList<QVariantMap> devices = enabled != nullptr ? *enabled : enabledDevices();
    for (const QVariantMap &d : devices)
    {
        QString key = d.value("key").toString();
        if (d.value("feedback").toBool() == false || d.value("kind").toString() != source)
            continue;
        if (d.value("waiting").toBool() || d.value("ledsWaiting").toBool())
            continue;
        if ((device.isEmpty() == false && key != device) || (onlyDevice.isEmpty() == false && key != onlyDevice))
            continue;
        if (d.value("controller").toString() == QLatin1String("smcpad"))
        {
            // the pad that sends its note, on its own channel: the one of the
            // state is the way it lights (100 % for a pad with no colours of
            // this controller). Its knobs and buttons have no light
            const quint32 own = m.value("channel").toUInt();
            const int note = int(own & 0x0FFF) - 128;
            if (note < 0 || note > 127)
                continue;
            // (mapped before this controller was known, its values are no
            // colours of its palette: green)
            const int velocity = isRgbPad(m) || value == 0 ? midiValue(uchar(value)) : 21;
            padLights(key)->light(int(own >> 12), note, velocity, isRgbPad(m) ? int(channel >> 12) + 1 : 7);
            log("out", key, describeMidi(own), velocity);
            continue;
        }
        quint32 universe = d.value("universe").toUInt();
        QVariant params = source == "osc" ? QVariant(m.value("key").toString()) : QVariant();
        io->sendFeedBack(universe, channel, uchar(value), params);
        log("out", key, source == "midi" ? describeMidi(channel) : m.value("key").toString(),
            source == "midi" ? midiValue(uchar(value)) : value);
    }
}

void ControlMapper::lightOff(const QVariantMap &m, const QString &onlyDevice)
{
    QString source = m.value("source").toString();
    if (m.value("feedback").toBool() == false || (source != "midi" && source != "osc"))
        return;
    // a fader with a motor stays where it is
    if (isButton(m.value("target").toString()) == false)
        return;

    quint32 channel = m.value("channel").toUInt();
    int id = m.value("id").toInt();
    // an RGB pad of the APC40 mkII: dark on every way it lights
    if (isApc40Pad(m))
    {
        for (const auto &message : ledMessages(m, 0, channel, 0, m_animatedLed.value(id)))
            sendToDevices(m, message.first, message.second, onlyDevice);
        m_sentFeedback.remove(id);
        return;
    }
    // 0 on the channel of the control: a note off, the LED goes dark
    sendToDevices(m, channel, 0, onlyDevice);
    // and on the MIDI channel of the last state, if it had its own (APC mini mk2)
    int stateChannel = m_sentFeedback.value(id, 0) >> 16;
    if (source == "midi" && stateChannel > 0)
    {
        quint32 lit = (quint32(stateChannel - 1) << 12) | (channel & 0x0FFF);
        if (lit != channel)
            sendToDevices(m, lit, 0, onlyDevice);
    }
    m_sentFeedback.remove(id);
}

void ControlMapper::lightsOff(const QString &onlyDevice)
{
    for (const QVariantMap &m : std::as_const(m_mappings))
        lightOff(m, onlyDevice);
    if (onlyDevice.isEmpty())
        m_sentFeedback.clear();
    // an SMC-PAD gets its own colours back, waited for while its port is open
    const QStringList pads = m_padLights.keys();
    for (const QString &key : pads)
    {
        if (onlyDevice.isEmpty() == false && key != onlyDevice)
            continue;
        // (not all of them in time: this still knows them for the next time)
        if (m_padLights.value(key)->restore(m_core->doc()->ioPluginCache()->plugin(key.section('|', 0, 0)), 1500))
            delete m_padLights.take(key);
    }
}

PadLights *ControlMapper::padLights(const QString &key)
{
    PadLights *lights = m_padLights.value(key);
    if (lights != nullptr)
        return lights;
    lights = new PadLights([this, key](const QByteArray &message) {
        const int universe = universeOf(key);
        OutputPatch *patch = universe < 0 ? nullptr
                                          : m_core->doc()->inputOutputMap()->feedbackPatch(quint32(universe));
        if (patch != nullptr)
            patch->sendSysEx(message);
    }, this);
    m_padLights.insert(key, lights);
    QLCIOPlugin *plugin = m_core->doc()->ioPluginCache()->plugin(key.section('|', 0, 0));
    if (plugin != nullptr && plugin->metaObject()->indexOfSignal("sysExReceived(quint32,quint32,QByteArray)") >= 0)
        connect(plugin, SIGNAL(sysExReceived(quint32,quint32,QByteArray)),
                this, SLOT(slotSysEx(quint32,quint32,QByteArray)), Qt::UniqueConnection);
    lights->start(false);
    return lights;
}

void ControlMapper::slotSysEx(quint32 universe, quint32, const QByteArray &message)
{
    for (auto it = m_padLights.cbegin(); it != m_padLights.cend(); ++it)
    {
        // (a line that two patches have comes with any universe)
        if (universe == UINT_MAX || int(universe) == universeOf(it.key()))
            it.value()->receive(message);
    }
}

void ControlMapper::stopFeedback()
{
    m_feedbackTimer->stop();
}

/*********************************************************************
 * The colours of the SHOW on the pads
 *********************************************************************/

bool ControlMapper::colourPad(const QVariantMap &m)
{
    if (isRgbPad(m))
        return true;
    // the pads of the first APC mini: notes 0-63 on MIDI channel 1
    const quint32 channel = m.value("channel").toUInt();
    const int code = int(channel & 0x0FFF);
    return m.value("controller").toString() == QLatin1String("apcmini") &&
           m.value("source").toString() == QLatin1String("midi") && (channel >> 12) == 0 && code >= 128 &&
           code <= 128 + 63;
}

QString ControlMapper::ledRgb(const QVariantMap &m)
{
    if (m.value("feedback").toBool() == false || colourPad(m) == false)
        return QString();
    const int on = ledValue(m, "on");
    if (on <= 0)
        return QString();
    return isRgbPad(m) ? LedColours::paletteColour(on) : LedColours::miniColour(on);
}

QList<ControlMapper::LedButton> ControlMapper::ledButtons() const
{
    QList<LedButton> buttons;
    ShowSurface *surface = m_core->surface();
    if (surface == nullptr)
        return buttons;
    for (const QVariantMap &b : surface->buttonItems(true))
    {
        const QVariantMap item = b.value("item").toMap();
        const QVariantMap target = ShowSurface::mappingTargetOf(item);
        if (target.isEmpty())
            continue;
        buttons.append({ b.value("page").toInt(), b.value("pageName").toString(), b.value("section").toString(),
                         b.value("cell").toInt(), ShowSurface::buttonColour(item), item, target,
                         b.value("hidden").toBool() });
    }
    return buttons;
}

int ControlMapper::findLedButton(const QVariantMap &m, const QList<LedButton> &buttons)
{
    const QString section = m.value("ledSection").toString();
    const int cell = m.value("ledCell", -1).toInt();
    int inSection = -1;
    QList<int> anywhere;
    for (int i = 0; i < buttons.count(); i++)
    {
        const LedButton &b = buttons.at(i);
        if (sameTarget(m, b.target) == false)
            continue;
        // (its place: the button there drives what it drives; hidden by a
        // table made smaller, it is still its button)
        if (b.section == section && b.cell == cell)
            return i;
        if (b.hidden)
            continue;
        if (b.section == section && inSection < 0)
            inSection = i;
        anywhere.append(i);
    }
    // moved in its section (two cells swapped)
    if (inSection >= 0)
        return inSection;
    // its section went: the button on what it drives elsewhere, when they
    // all show one colour (else which one is a guess: none)
    if (anywhere.isEmpty())
        return -1;
    for (int i : std::as_const(anywhere))
        if (buttons.at(i).colour != buttons.at(anywhere.first()).colour)
            return -1;
    return anywhere.first();
}

bool ControlMapper::canLinkLeds(const QVariantMap &m, const QString &from) const
{
    const QString target = m.value("target").toString();
    if (colourPad(m) == false || keepsOwnColours(target) || isButton(target) == false)
        return false;
    if (from == QLatin1String("slot"))
        return isSlotLedTarget(target);
    return from == QLatin1String("button");
}

QString ControlMapper::linkColour(const QVariantMap &m, const QList<LedButton> *buttons) const
{
    const QString from = m.value("ledFrom").toString();
    if (from == QLatin1String("button"))
    {
        const QList<LedButton> all = buttons != nullptr ? *buttons : ledButtons();
        const int at = findLedButton(m, all);
        return at < 0 ? QString() : all.at(at).colour;
    }
    // (a playback bound to its function, its page deleted: no slot any more)
    if (from == QLatin1String("slot") && m_core->playbacks() != nullptr && m.value("functionId", -1).toInt() < 0)
        return m_core->playbacks()->slotColour(m.value("pbPage", -1).toInt(), m.value("slot", -1).toInt());
    return QString();
}

bool ControlMapper::settleLink(QVariantMap &m, bool fresh, const QList<LedButton> *buttons) const
{
    const QString from = m.value("ledFrom").toString();
    // (a link this version doesn't know stays as it is)
    if (from != QLatin1String("button") && from != QLatin1String("slot"))
        return false;
    if (canLinkLeds(m, from) == false)
    {
        // (a control this version doesn't light in colour, from a show of a
        // later one: its link stays, unpainted, until it is learnt or edited)
        if (fresh == false && colourPad(m) == false)
            return false;
        dropLink(m);
        return true;
    }
    bool changed = false;
    QString colour;
    if (from == QLatin1String("button"))
    {
        const QList<LedButton> all = buttons != nullptr ? *buttons : ledButtons();
        const int at = findLedButton(m, all);
        // (not found: it keeps the colours it has, and its link)
        if (at < 0)
            return false;
        const LedButton &b = all.at(at);
        if (m.value("ledSection").toString() != b.section || m.value("ledCell", -1).toInt() != b.cell)
        {
            m.insert("ledSection", b.section);
            m.insert("ledCell", b.cell);
            changed = true;
        }
        colour = b.colour;
    }
    else
    {
        colour = linkColour(m);
    }
    if (colour.isEmpty() == false && paintLeds(m, colour, fresh))
        changed = true;
    return changed;
}

bool ControlMapper::syncLinkedLeds(bool playbacks)
{
    const QString from = playbacks ? QStringLiteral("slot") : QStringLiteral("button");
    // (the SHOW walked once, and only when a LED is linked to it)
    QList<LedButton> buttons;
    bool read = false;
    bool changed = false;
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("ledFrom").toString() != from)
            continue;
        if (playbacks == false && read == false)
        {
            buttons = ledButtons();
            read = true;
        }
        // (linked while its link had no colour: it takes it whole, once)
        const int id = m.value("id").toInt();
        const bool fresh = m_unpainted.contains(id);
        if (settleLink(m, fresh, playbacks ? nullptr : &buttons))
            changed = true;
        if (fresh && (m.value("ledFrom").toString() != from ||
                      linkColour(m, playbacks ? nullptr : &buttons).isEmpty() == false))
            m_unpainted.remove(id);
    }
    return changed;
}

QVariantMap ControlMapper::ledLink(int id) const
{
    const QVariantMap m = mapping(id);
    const QString target = m.value("target").toString();
    const QString from = m.value("ledFrom").toString();
    const QString controller = m.value("controller").toString();
    QVariantMap link;
    link.insert("from", from);
    link.insert("canLink", canLinkLeds(m, "button"));
    link.insert("safety", colourPad(m) && keepsOwnColours(target));
    link.insert("hasDim", controller != QLatin1String("apcmini"));
    link.insert("dimOff", m.value("offValue").toInt() != 0);
    QString colour;
    QString label;
    QString pageName;
    if (from == QLatin1String("button"))
    {
        const QList<LedButton> buttons = ledButtons();
        const int at = findLedButton(m, buttons);
        if (at >= 0)
        {
            const LedButton &b = buttons.at(at);
            colour = b.colour;
            label = b.item.value("label").toString();
            if (label.isEmpty())
                label = describeTarget(m);
            pageName = b.pageName;
        }
    }
    else if (from == QLatin1String("slot"))
    {
        colour = linkColour(m);
        PlaybackManager *pb = m_core->playbacks();
        if (pb != nullptr && colour.isEmpty() == false)
        {
            const int page = m.value("pbPage", -1).toInt();
            const QVariantMap info = pb->slotInfo(page, m.value("slot").toInt());
            label = info.value("label").toString();
            if (label.isEmpty())
                label = info.value("name").toString();
            pageName = pb->pageNames().value(pb->resolvePage(page));
        }
    }
    link.insert("colour", colour);
    link.insert("broken", (from == QLatin1String("button") || from == QLatin1String("slot")) && colour.isEmpty());
    link.insert("label", label);
    link.insert("pageName", pageName);
    link.insert("noColour", controller == QLatin1String("apcmini") && colour.isEmpty() == false &&
                                LedColours::miniOf(colour) < 0);
    return link;
}

QVariantList ControlMapper::linkCandidates(int id) const
{
    const QVariantMap m = mapping(id);
    QVariantList list;
    if (m.isEmpty() || canLinkLeds(m, "button") == false)
        return list;
    for (const LedButton &b : ledButtons())
    {
        if (b.hidden || sameTarget(m, b.target) == false)
            continue;
        QString label = b.item.value("label").toString();
        if (label.isEmpty())
            label = describeTarget(m);
        const QString title = m_core->surface()->section(b.page, b.section).value("title").toString();
        list.append(QVariantMap({ { "page", b.page }, { "pageName", b.pageName }, { "section", b.section },
                                  { "sectionTitle", title }, { "cell", b.cell }, { "label", label },
                                  { "colour", b.colour } }));
    }
    return list;
}

bool ControlMapper::linkLeds(int id, const QString &section, int cell)
{
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("id").toInt() != id)
            continue;
        if (canLinkLeds(m, "button") == false)
            return false;
        // (that button, when it drives what the mapping drives)
        const QList<LedButton> buttons = ledButtons();
        bool there = false;
        for (const LedButton &b : buttons)
            if (b.hidden == false && b.section == section && b.cell == cell && sameTarget(m, b.target))
                there = true;
        if (there == false)
            return false;
        m.insert("ledFrom", "button");
        m.insert("ledSection", section);
        m.insert("ledCell", cell);
        settleLink(m, true, &buttons);
        m_unpainted.remove(id);
        m_sentFeedback.remove(id);
        m_core->doc()->setModified();
        emit mappingsChanged();
        return true;
    }
    return false;
}

void ControlMapper::unlinkLeds(int id)
{
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("id").toInt() != id || m.value("ledFrom").toString().isEmpty())
            continue;
        dropLink(m);
        m_unpainted.remove(id);
        m_core->doc()->setModified();
        emit mappingsChanged();
        return;
    }
}

void ControlMapper::setLedOffDim(int id, bool dim)
{
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("id").toInt() != id)
            continue;
        const QString colour = linkColour(m);
        const QVariantMap values = LedColours::valuesFor(m.value("controller").toString(), colour);
        const int off = dim && colour.isEmpty() == false ? values.value("offValue").toInt() : 0;
        if (values.isEmpty() || m.value("offValue").toInt() == off)
            return;
        m.insert("offValue", off);
        m_sentFeedback.remove(id);
        m_core->doc()->setModified();
        emit mappingsChanged();
        return;
    }
}

QVariantMap ControlMapper::takeShowColours(const QString &deviceKey)
{
    int linked = 0;
    int ambiguous = 0;
    int none = 0;
    int already = 0;
    // (linked to a colour the controller hasn't, the first APC mini's blue:
    // its own colours until its button takes one it has)
    int noColour = 0;
    auto count = [&linked, &noColour](const QVariantMap &m, const QString &colour) {
        if (LedColours::valuesFor(m.value("controller").toString(), colour).isEmpty())
            noColour++;
        else
            linked++;
    };
    const QList<LedButton> buttons = ledButtons();
    for (QVariantMap &m : m_mappings)
    {
        if (m.value("device").toString() != deviceKey || canLinkLeds(m, "button") == false)
            continue;
        const QString from = m.value("ledFrom").toString();
        if (from.isEmpty() == false)
        {
            // (a link of a later version: as it is, not counted)
            if (from == QLatin1String("button") || from == QLatin1String("slot"))
                already++;
            continue;
        }
        QList<int> matches;
        for (int i = 0; i < buttons.count(); i++)
            if (buttons.at(i).hidden == false && sameTarget(m, buttons.at(i).target))
                matches.append(i);
        if (matches.isEmpty())
        {
            // a button of a playback no button of the SHOW has: the colour
            // of the playback
            const QString target = m.value("target").toString();
            m.insert("ledFrom", "slot");
            const QString colour = isSlotLedTarget(target) ? linkColour(m) : QString();
            if (colour.isEmpty() == false)
            {
                settleLink(m, true);
                count(m, colour);
            }
            else
            {
                dropLink(m);
                none++;
            }
            continue;
        }
        bool oneColour = true;
        for (int i : std::as_const(matches))
            if (buttons.at(i).colour != buttons.at(matches.first()).colour)
                oneColour = false;
        if (oneColour == false)
        {
            ambiguous++;
            continue;
        }
        const LedButton &b = buttons.at(matches.first());
        m.insert("ledFrom", "button");
        m.insert("ledSection", b.section);
        m.insert("ledCell", b.cell);
        settleLink(m, true, &buttons);
        count(m, b.colour);
    }
    if (linked > 0 || noColour > 0)
    {
        m_sentFeedback.clear();
        m_core->doc()->setModified();
        emit mappingsChanged();
    }
    return QVariantMap({ { "linked", linked }, { "ambiguous", ambiguous }, { "none", none }, { "already", already },
                         { "noColour", noColour } });
}

/*********************************************************************
 * Load & Save
 *********************************************************************/

bool ControlMapper::saveXML(QXmlStreamWriter *doc) const
{
    writeMappings(doc, m_mappings);
    return true;
}

bool ControlMapper::loadXML(QXmlStreamReader &root, bool add)
{
    if (root.name() != KXMLDTCMappings)
        return false;

    QSet<int> ids;
    // the controls that have a mapping
    auto placeOf = [](const QVariantMap &m) {
        return controlOf(m) + (m.value("shift").toBool() ? QStringLiteral("\nshift") : QString());
    };
    QSet<QString> mapped;
    if (add)
    {
        for (const QVariantMap &m : std::as_const(m_mappings))
        {
            ids.insert(m.value("id").toInt());
            mapped.insert(placeOf(m));
        }
    }
    else
    {
        // (a control being learnt was for the show before: its IDs are reused)
        dropPendingLearn();
        m_mappings.clear();
        m_unpainted.clear();
        m_pressed.clear();
        m_heldAs.clear();
        m_music.clear();
        m_groupBank = m_sceneBank = 0;
        m_flashScene.clear();
        m_flashPressed.clear();
        m_mixerFlashes.clear();
        m_applied.clear();
        m_physical.clear();
        m_touch.clear();
        m_sceneOn.clear();
        m_fadeOutUntil.clear();
        m_animatedLed.clear();
        m_lastId = 0;
    }
    QList<int> renumbered;
    while (root.readNextStartElement())
    {
        if (root.name() == KXMLDTCMapping)
        {
            const QVariantMap defaults = defaultsFor(root.attributes().value("target").toString());
            QVariantMap m = defaults;
            for (const QXmlStreamAttribute &attr : root.attributes())
            {
                QString key = attr.name().toString();
                QString text = attr.value().toString();
                bool ok = false;
                int number = text.toInt(&ok);
                if (key == "device" || key == "key" || key == "source" || key == "target" || key == "mode" ||
                    key == "ledFrom" || key == "ledSection" || key == "pageId" || key == "oscPath" || key == "oscValue")
                    m.insert(key, text);
                else if (text == "true" || text == "false")
                    m.insert(key, text == "true");
                else if (key == "channel")
                    m.insert(key, text.toUInt());
                else if (ok)
                    m.insert(key, number);
                // a key that is a number, with a wrong one (a damaged file),
                // keeps its default; what this version doesn't know stays as it is
                else if (defaults.contains(key) == false || defaults.value(key).typeId() == QMetaType::QString)
                    m.insert(key, text);
            }
            normalizeMapping(m);
            if (mapped.contains(placeOf(m)))
            {
                root.skipCurrentElement();
                continue;
            }
            // (the keys of the link of a LED at their defaults, a damaged
            // file: as none, as they save)
            for (const char *key : { "ledFrom", "ledSection", "ledCell" })
                if (m.contains(key) && unsavedDefault(key, m.value(key)))
                    m.remove(key);
            // each mapping is edited and deleted by its ID: one without a
            // valid one, or with the ID of another (a damaged file), gets a
            // new one once they are all read
            bool idOk = false;
            const int id = m.value("id").toInt(&idOk);
            if (idOk && id > 0 && id < INT_MAX / 2 && ids.contains(id) == false)
            {
                ids.insert(id);
                m_lastId = qMax(m_lastId, id);
            }
            else
            {
                renumbered.append(int(m_mappings.count()));
            }
            m_mappings.append(m);
        }
        root.skipCurrentElement();
    }
    for (int index : std::as_const(renumbered))
        m_mappings[index].insert("id", ++m_lastId);

    // a mapping on a function that isn't there drives nothing, as when it
    // is deleted (a function made later gets its ID)
    QSet<quint32> missing;
    for (const QVariantMap &m : std::as_const(m_mappings))
    {
        const int fid = m.value("functionId", -1).toInt();
        if (fid >= 0 && m_core->doc()->function(quint32(fid)) == nullptr)
            missing.insert(quint32(fid));
    }
    for (quint32 fid : std::as_const(missing))
        slotFunctionRemoved(fid);
    // (the colours of the SHOW) the LEDs linked to its buttons and to the
    // playbacks take their colours as they are now (a SHOW read before the
    // mappings, a show edited elsewhere). Not a change of the show
    syncLinkedLeds(false);
    syncLinkedLeds(true);

    m_sentFeedback.clear();
    m_keysDown.clear();
    emit mappingsChanged();
    // the Pause key is the show stop's now: a mapping learnt on it before
    // keeps it (nothing changes for that show), and the show stop has its
    // other controls there. Said once the show is open (its names all there)
    if (pauseMapped())
        QMetaObject::invokeMethod(this, [this]() { tellPauseKey(); }, Qt::QueuedConnection);
    return true;
}

/*********************************************************************
 * Targets without a mapping
 *********************************************************************/

void ControlMapper::pressTarget(const QVariantMap &target, bool pressed)
{
    applyTarget(target, pressed, true);
}

void ControlMapper::applyTarget(const QVariantMap &target, bool pressed, bool select)
{
    // (barra de pestañas · ola 2) a button of the SHOW, the phone or a cue
    // never changes the page of the desk (a show edited by hand); ola 3:
    // nor the page of its SHOW
    if (target.value("target").toString() == QLatin1String("appPage") ||
        isShowPageTarget(target.value("target").toString()))
        return;
    QVariantMap m = defaultsFor(target.value("target").toString());
    for (auto it = target.cbegin(); it != target.cend(); ++it)
        m.insert(it.key(), it.value());
    applyButton(m, pressed, select);
}

void ControlMapper::stopTarget(const QVariantMap &target)
{
    QVariantMap m = defaultsFor(target.value("target").toString());
    for (auto it = target.cbegin(); it != target.cend(); ++it)
        m.insert(it.key(), it.value());

    const QString kind = m.value("target").toString();
    if (kind == "scene" || kind == "sceneIndex")
    {
        const quint32 fid = functionOf(m);
        Function *f = m_core->doc()->function(fid);
        if (f == nullptr)
            return;
        // (in its group, as a press with Stop)
        if (Zone *owner = zoneOwning(fid))
            owner->stop(fid);
        else if ((f->isRunning() || f->stopped() == false) && heldByFader(fid) == false)
            f->stop(FunctionParent::master());
    }
    else if (kind == "groupRelease" || kind == "groupNext" || kind == "groupPrevious")
    {
        // its group released, or all of them (a deleted group: none; every
        // group: what they played can be brought back)
        ZoneManager *zones = m_core->zones();
        if (m.value("zoneId").toInt() == ALL_GROUPS)
            m_core->releaseGroups();
        else if (Zone *zone = zones->zoneById(m.value("zoneId").toUInt()))
            zone->stopAll();
    }
    else if (isSlotTarget(kind) && kind != "playbackFader" && kind != "playbackLiveTime")
    {
        // the playback released (a function: wherever it is)
        PlaybackManager *pb = m_core->playbacks();
        const int fid = isFunctionTarget(kind) ? m.value("functionId", -1).toInt() : -1;
        if (fid >= 0)
            pb->releaseFunction(fid);
        else
            pb->release(m.value("pbPage", -1).toInt(), m.value("slot").toInt());
    }
    else if (kind == "palette")
    {
        m_core->palettes()->setLive(m.value("paletteId").toInt(), m.value("groupId", -1).toInt(), false,
                                    m.value("fadeOut").toInt());
    }
    else if (kind == "armEffects")
    {
        // (the arming stopped: disarmed, the safe way)
        m_core->safety()->disarm(QStringLiteral("hand"));
    }
    // (the show stop: only held a second takes it away, never a right click)
}

void ControlMapper::setTargetLevel(const QVariantMap &target, qreal level)
{
    QVariantMap m = defaultsFor(target.value("target").toString());
    for (auto it = target.cbegin(); it != target.cend(); ++it)
        m.insert(it.key(), it.value());
    applyFader(m, qBound(0.0, level, 1.0));
}

QSet<quint32> ControlMapper::flashScenes() const
{
    QSet<quint32> pressed;
    for (auto it = m_flashPressed.cbegin(); it != m_flashPressed.cend(); ++it)
        pressed.insert(it.key());
    return pressed;
}

int ControlMapper::targetState(const QVariantMap &target) const
{
    QVariantMap m = defaultsFor(target.value("target").toString());
    for (auto it = target.cbegin(); it != target.cend(); ++it)
        m.insert(it.key(), it.value());
    return buttonState(m);
}

qreal ControlMapper::targetLevel(const QVariantMap &target) const
{
    QVariantMap m = defaultsFor(target.value("target").toString());
    for (auto it = target.cbegin(); it != target.cend(); ++it)
        m.insert(it.key(), it.value());
    return faderValue(m);
}

int ControlMapper::cueIndexOf(const QVariantMap &target) const
{
    // a cue of a cuelist is bound to that cue (uids stay when cues are
    // recorded, deleted or renumbered around it); a slot or an older
    // button without it, to its place in the list
    const quint32 uid = target.value("cueUid", 0).toUInt();
    const int fid = isFunctionTarget(target.value("target").toString()) ? target.value("functionId", -1).toInt() : -1;
    if (uid == 0 || fid < 0)
        return target.value("cue").toInt();
    const Cuelist *cuelist = qobject_cast<const Cuelist *>(m_core->doc()->function(quint32(fid)));
    return cuelist != nullptr ? cuelist->indexOfUid(uid) : -1;
}

/*********************************************************************
 * The actions of the cues
 *********************************************************************/

void ControlMapper::slotCueActions(quint32 functionId, quint32 cueUid)
{
    const Cuelist *cuelist = qobject_cast<const Cuelist *>(m_core->doc()->function(functionId));
    const int index = cuelist != nullptr ? cuelist->indexOfUid(cueUid) : -1;
    if (index < 0)
        return;

    // the same cue again, so soon: cuelists that start each other (A starts
    // B, which starts A) stop there
    const qint64 now = m_actionClock.elapsed();
    m_actionsRun.removeIf([now](QHash<QPair<quint32, quint32>, qint64>::iterator it) { return now - it.value() >= 200; });
    const QPair<quint32, quint32> key(functionId, cueUid);
    if (m_actionsRun.contains(key))
        return;
    m_actionsRun.insert(key, now);
    // the lists whose actions started this one, just now: its actions don't
    // start them again (lists that start each other on every cue stop too)
    m_actionChain.removeIf([now](QHash<quint32, QPair<QSet<quint32>, qint64>>::iterator it) {
        return now - it.value().second >= 200;
    });
    const QSet<quint32> chain = m_actionChain.value(functionId).first;

    const QList<Cuelist::CueAction> actions = cuelist->cueAt(index).actions;
    for (const Cuelist::CueAction &action : actions)
    {
        const QVariantMap target = CuelistEditor::actionToMap(action);
        const QString kind = target.value("target").toString();
        const int fid = target.value("functionId", -1).toInt();
        // (on the list itself: a link of the cue does that)
        if (fid == int(functionId))
            continue;
        // a cue never arms the special effects, holds the show stop, brings
        // back what Stop all stopped nor fades to black (a show edited by hand)
        // (Parte 2 · 5: nor says the problems of the health pilot were seen)
        if (kind == "armEffects" || kind == "showStop" || kind == "recoverStopped" || kind == "fadeToBlack" ||
            kind == "health")
            continue;
        if ((kind == "playbackGo" || kind == "playbackGoTo") && fid >= 0)
        {
            if (chain.contains(quint32(fid)))
                continue;
            m_actionChain.insert(quint32(fid), qMakePair(chain + QSet<quint32>({ functionId }), now));
        }
        if (kind == "bpm")
            m_core->setBpm(qBound(20, target.value("value").toInt(), 300));
        // releasing all of them, or a group, never releases the list itself
        else if (kind == "playbackReleaseAll")
            m_core->playbacks()->releaseAll(int(functionId));
        else if (kind == "groupRelease")
            releaseGroups(target.value("zoneId").toInt(), functionId);
        // a scene it starts isn't the selected scene: nobody pressed it
        else
            applyTarget(target, true, false);
    }
}

void ControlMapper::releaseGroups(int zoneId, quint32 except)
{
    // its group, or all of them (a deleted group: none)
    ZoneManager *zones = m_core->zones();
    QList<Zone *> released;
    if (zoneId == ALL_GROUPS)
    {
        for (int i = 0; i < zones->count(); i++)
            released.append(zones->zone(i));
    }
    else if (Zone *zone = zoneId >= 0 ? zones->zoneById(quint32(zoneId)) : nullptr)
    {
        released.append(zone);
    }
    for (Zone *zone : std::as_const(released))
    {
        const QList<quint32> running = zone->activeFunctions();
        for (quint32 fid : running)
            if (fid != except)
                zone->stop(fid);
    }
}
