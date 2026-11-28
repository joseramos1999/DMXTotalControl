/*
  DMX Total Control
  midiwatcher.cpp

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

#include <QMetaObject>
#include <QDebug>
#include <QSet>

#include "midiwatcher.h"
#include "sessionlog.h"
#include "inputoutputmap.h"
#include "ioplugincache.h"
#include "outputpatch.h"
#include "inputpatch.h"
#include "qlcioplugin.h"
#include "doc.h"

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#include <dbt.h>
#include <cstddef>
#include <cwchar>
#endif

/** After the last poke, the check */
static const int KDebounceMs = 300;
/** After that check, two more (ms after it) */
static const QList<int> KFollowUpsMs = { 1500, 4000 };
/** Between two looks while a MIDI patch waits for its port */
static const int KPollMs = 3000;

MidiWatcher::MidiWatcher(Doc *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
    , m_followUps(KFollowUpsMs)
    , m_nextFollowUp(0)
    , m_checks(0)
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(KDebounceMs);
    connect(&m_debounce, &QTimer::timeout, this, &MidiWatcher::debounced);
    m_followUp.setSingleShot(true);
    connect(&m_followUp, &QTimer::timeout, this, &MidiWatcher::followUp);
    m_poll.setInterval(KPollMs);
    connect(&m_poll, &QTimer::timeout, this, &MidiWatcher::pollTick);
    // (the patches of the start, once the event loop runs; a plugin loaded
    // later is listened to once it is ready: the cache tells it before)
    QTimer::singleShot(0, this, &MidiWatcher::update);
    if (doc != nullptr)
        connect(doc->ioPluginCache(), SIGNAL(pluginLoaded(QString)), this, SLOT(update()), Qt::QueuedConnection);
}

MidiWatcher::~MidiWatcher()
{
    m_debounce.stop();
    m_followUp.stop();
    m_poll.stop();
}

bool MidiWatcher::isWatchable(const QLCIOPlugin *plugin)
{
    return plugin != nullptr && plugin->name().contains(QLatin1String("MIDI"), Qt::CaseInsensitive) &&
           plugin->metaObject()->indexOfMethod("rescanIfChanged(bool)") >= 0;
}

bool MidiWatcher::findsPortsByItself(const QLCIOPlugin *plugin)
{
    return isWatchable(plugin) && plugin->property(KPluginKeepsOpenLines).toBool();
}

QList<QLCIOPlugin *> MidiWatcher::plugins() const
{
    QList<QLCIOPlugin *> list;
    if (m_doc.isNull())
        return list;
    for (QLCIOPlugin *plugin : m_doc->ioPluginCache()->plugins())
    {
        if (isWatchable(plugin))
            list.append(plugin);
    }
    return list;
}

bool MidiWatcher::isDeviceChange(const void *message)
{
#if defined(Q_OS_WIN)
    const MSG *msg = static_cast<const MSG *>(message);
    if (msg == nullptr || msg->message != WM_DEVICECHANGE)
        return false;
    // (an arrival or a removal of any class of device: raw USB, the audio
    // and MIDI interfaces of the kernel, Bluetooth; and the device tree that
    // changed, which every window gets without asking)
    return msg->wParam == DBT_DEVICEARRIVAL || msg->wParam == DBT_DEVICEREMOVECOMPLETE ||
           msg->wParam == DBT_DEVNODES_CHANGED;
#else
    Q_UNUSED(message)
    return false;
#endif
}

QString MidiWatcher::removedInterface(const void *message)
{
#if defined(Q_OS_WIN)
    const MSG *msg = static_cast<const MSG *>(message);
    if (msg == nullptr || msg->message != WM_DEVICECHANGE || msg->wParam != DBT_DEVICEREMOVECOMPLETE || msg->lParam == 0)
        return QString();
    const DEV_BROADCAST_HDR *header = reinterpret_cast<const DEV_BROADCAST_HDR *>(msg->lParam);
    if (header->dbch_devicetype != DBT_DEVTYP_DEVICEINTERFACE || header->dbch_size < sizeof(DEV_BROADCAST_DEVICEINTERFACE_W))
        return QString();
    // (the window is a Unicode one: the wide form; its name ends within its
    // size, whatever it says)
    const DEV_BROADCAST_DEVICEINTERFACE_W *device = reinterpret_cast<const DEV_BROADCAST_DEVICEINTERFACE_W *>(header);
    const size_t room = (header->dbch_size - offsetof(DEV_BROADCAST_DEVICEINTERFACE_W, dbcc_name)) / sizeof(wchar_t);
    return QString::fromWCharArray(device->dbcc_name, qsizetype(wcsnlen(device->dbcc_name, room)));
#else
    Q_UNUSED(message)
    return QString();
#endif
}

bool MidiWatcher::nativeMessage(const void *message)
{
    if (isDeviceChange(message) == false)
        return false;
    // a device that went, named: the ports open on it are lost now (it may
    // be back in the same USB port before the look, under the same names:
    // its handles dead, which a look by names never sees)
    const QString removed = removedInterface(message);
    if (removed.isEmpty() == false)
        tellRemoved(removed);
    poke();
    return true;
}

bool MidiWatcher::tellRemoved(const QString &path)
{
    attach();
    bool any = false;
    for (QLCIOPlugin *plugin : plugins())
    {
        if (plugin->metaObject()->indexOfMethod("interfaceRemoved(QString)") < 0)
            continue;
        bool lost = false;
        if (QMetaObject::invokeMethod(plugin, "interfaceRemoved", Qt::DirectConnection, Q_RETURN_ARG(bool, lost),
                                      Q_ARG(QString, path)) && lost)
        {
            any = true;
            qCInfo(lcDtc).noquote() << "MIDI: Windows says a device whose ports were open went:" << plugin->name();
        }
    }
    return any;
}

void MidiWatcher::poke()
{
    // (a burst of messages: one check, after the last one; the follow-ups
    // start again from it)
    m_followUp.stop();
    m_debounce.start();
}

void MidiWatcher::debounced()
{
    checkNow(false);
    m_nextFollowUp = 0;
    if (m_followUps.isEmpty() == false)
        m_followUp.start(qMax(0, m_followUps.first()));
}

void MidiWatcher::followUp()
{
    // (a port that came now but didn't open, opened before Windows was done
    // with it: its patch tries it again)
    checkNow(anyNotOpen());
    m_nextFollowUp++;
    if (m_nextFollowUp < m_followUps.size())
        m_followUp.start(qMax(0, m_followUps.at(m_nextFollowUp) - m_followUps.at(m_nextFollowUp - 1)));
}

void MidiWatcher::pollTick()
{
    if (anyWaiting() == false && anyNotOpen() == false)
    {
        m_poll.stop();
        return;
    }
    checkNow(false);
    // a port there that didn't open (another program held it, it was opened
    // too early): its patch tries it again, nothing else is touched (no
    // forced look: that would reconnect every patch of the plugin)
    if (retryNotOpen())
        emit portsRetried();
    update();
}

void MidiWatcher::attach()
{
    for (QLCIOPlugin *plugin : plugins())
    {
        bool known = false;
        for (const QPointer<QObject> &attached : std::as_const(m_attached))
            known = known || attached.data() == plugin;
        if (known)
            continue;
        m_attached.append(plugin);
        // a port lost while open (winmm closed it, refused a message): it
        // counts as gone at the next look, which comes soon
        if (plugin->metaObject()->indexOfSignal("deviceLost()") >= 0)
            connect(plugin, SIGNAL(deviceLost()), this, SLOT(poke()));
        // (the ports there now, for the log of what comes and goes)
        m_inputs.insert(plugin->name(), plugin->inputs());
        m_outputs.insert(plugin->name(), plugin->outputs());
        qCInfo(lcDtc).noquote() << "MIDI ports:" << m_inputs.value(plugin->name()).size() << "input(s),"
                                << m_outputs.value(plugin->name()).size() << "output(s)"
                                << (findsPortsByItself(plugin) ? "(watched while the program runs)" : "");
    }
    // (the plugins that went)
    for (int i = m_attached.size() - 1; i >= 0; i--)
    {
        if (m_attached.at(i).isNull())
            m_attached.removeAt(i);
    }
}

/** The ports of $now that aren't in $before (a name twice: the second one
 *  is new when $before had it once) */
static QStringList portsAdded(const QStringList &before, const QStringList &now)
{
    QHash<QString, int> left;
    for (const QString &port : before)
        left[port]++;
    QStringList added;
    for (const QString &port : now)
    {
        if (left.value(port) > 0)
            left[port]--;
        else
            added.append(port);
    }
    return added;
}

/** "in "APC mini mk2", out "APC mini mk2"" */
static QString portsText(const QStringList &inputs, const QStringList &outputs)
{
    QStringList parts;
    for (const QString &port : inputs)
        parts.append(QStringLiteral("in \"%1\"").arg(port));
    for (const QString &port : outputs)
        parts.append(QStringLiteral("out \"%1\"").arg(port));
    return parts.join(QStringLiteral(", "));
}

void MidiWatcher::logPorts(QLCIOPlugin *plugin)
{
    const QString name = plugin->name();
    const QStringList inputs = plugin->inputs();
    const QStringList outputs = plugin->outputs();
    const QStringList inputsBefore = m_inputs.value(name);
    const QStringList outputsBefore = m_outputs.value(name);
    const QString came = portsText(portsAdded(inputsBefore, inputs), portsAdded(outputsBefore, outputs));
    const QString went = portsText(portsAdded(inputs, inputsBefore), portsAdded(outputs, outputsBefore));
    if (came.isEmpty() == false)
        qCInfo(lcDtc).noquote() << "MIDI ports connected:" << came;
    if (went.isEmpty() == false)
        qCInfo(lcDtc).noquote() << "MIDI ports disconnected:" << went;
    // (only renumbered: the same ports, in another order)
    if (came.isEmpty() && went.isEmpty() && (inputs != inputsBefore || outputs != outputsBefore))
        qCInfo(lcDtc).noquote() << "MIDI ports numbered anew:" << portsText(inputs, outputs);
    m_inputs.insert(name, inputs);
    m_outputs.insert(name, outputs);
}

bool MidiWatcher::checkNow(bool force)
{
    attach();
    bool any = false;
    for (QLCIOPlugin *plugin : plugins())
    {
        bool changed = false;
        // (the plugin compares, keeps its ports there open and tells the
        // engine once; this thread, at once)
        if (QMetaObject::invokeMethod(plugin, "rescanIfChanged", Qt::DirectConnection,
                                      Q_RETURN_ARG(bool, changed), Q_ARG(bool, force)) == false)
            continue;
        if (changed)
        {
            any = true;
            logPorts(plugin);
        }
    }
    m_checks++;
    emit checked(any);
    update();
    return any;
}

namespace
{

/** A patch of a MIDI plugin: an input one, or an output one (LEDs, DMX) */
struct MidiPatch
{
    InputPatch *input = nullptr;
    OutputPatch *output = nullptr;
};

} // namespace

/** The MIDI patches of $doc: whether some waits for its port, and those that
 *  have it there but not open ($notOpen, may be null): only of a plugin that
 *  finds its ports by itself (the others would close their ports to try
 *  again), and never one whose port is open already for another universe (a
 *  QLC+ show that patches one input into two universes: the second one never
 *  opens, nothing to try again) */
static void patchStates(Doc *doc, bool *waiting, QList<MidiPatch> *notOpen)
{
    *waiting = false;
    if (doc == nullptr)
        return;
    InputOutputMap *io = doc->inputOutputMap();
    // (the ports open: by plugin, line and way)
    QSet<QString> open;
    auto port = [](const QLCIOPlugin *plugin, quint32 line, bool input) {
        return QStringLiteral("%1|%2|%3").arg(plugin->name()).arg(line).arg(input ? QLatin1Char('i') : QLatin1Char('o'));
    };
    QList<MidiPatch> closed;
    auto output = [&](OutputPatch *patch) {
        if (patch == nullptr || patch->isPatched() == false || MidiWatcher::isWatchable(patch->plugin()) == false)
            return;
        if (patch->lineGone())
            *waiting = true;
        else if (patch->isOpen())
            open.insert(port(patch->plugin(), patch->output(), false));
        else if (MidiWatcher::findsPortsByItself(patch->plugin()))
            closed.append({ nullptr, patch });
    };
    for (quint32 u = 0; u < io->universesCount(); u++)
    {
        InputPatch *input = io->inputPatch(u);
        if (input != nullptr && input->isPatched() && MidiWatcher::isWatchable(input->plugin()))
        {
            if (input->lineGone())
                *waiting = true;
            else if (input->isOpen())
                open.insert(port(input->plugin(), input->input(), true));
            else if (MidiWatcher::findsPortsByItself(input->plugin()))
                closed.append({ input, nullptr });
        }
        output(io->feedbackPatch(u));
        for (int i = 0; i < io->outputPatchesCount(u); i++)
            output(io->outputPatch(u, i));
    }
    if (notOpen == nullptr)
        return;
    for (const MidiPatch &patch : std::as_const(closed))
    {
        const bool shared = patch.input != nullptr ? open.contains(port(patch.input->plugin(), patch.input->input(), true))
                                                   : open.contains(port(patch.output->plugin(), patch.output->output(), false));
        if (shared == false)
            notOpen->append(patch);
    }
}

bool MidiWatcher::anyWaiting() const
{
    bool waiting;
    patchStates(m_doc.data(), &waiting, nullptr);
    return waiting;
}

bool MidiWatcher::anyNotOpen() const
{
    bool waiting;
    QList<MidiPatch> notOpen;
    patchStates(m_doc.data(), &waiting, &notOpen);
    return notOpen.isEmpty() == false;
}

bool MidiWatcher::retryNotOpen()
{
    if (m_doc.isNull() || m_doc->isClearingOrLoading())
        return false;
    bool waiting;
    QList<MidiPatch> notOpen;
    patchStates(m_doc.data(), &waiting, &notOpen);
    bool opened = false;
    for (const MidiPatch &patch : std::as_const(notOpen))
    {
        // (the plugin keeps its ports open: only this one is opened)
        if (patch.input != nullptr)
        {
            patch.input->reconnect();
            opened = opened || patch.input->isOpen();
        }
        else
        {
            patch.output->reconnect();
            opened = opened || patch.output->isOpen();
        }
    }
    if (opened)
        qCInfo(lcDtc) << "MIDI: a port there that didn't open opens now";
    return opened;
}

bool MidiWatcher::isPolling() const
{
    return m_poll.isActive();
}

void MidiWatcher::update()
{
    if (m_doc.isNull() || m_doc->isClearingOrLoading())
        return;
    // (a plugin loaded since: its lost ports told)
    attach();
    bool waiting;
    QList<MidiPatch> closed;
    patchStates(m_doc.data(), &waiting, &closed);
    const bool notOpen = closed.isEmpty() == false;
    const bool needed = waiting || notOpen;
    if (needed && m_poll.isActive() == false)
    {
        qCInfo(lcDtc) << "MIDI: a port is" << (waiting ? "waited for" : "there but not open") << "- looking every"
                      << m_poll.interval() / 1000.0 << "s";
        m_poll.start();
    }
    else if (needed == false && m_poll.isActive())
    {
        qCInfo(lcDtc) << "MIDI: every port of the patches is open, no more looks";
        m_poll.stop();
    }
}

void MidiWatcher::setIntervalsForTests(int debounceMs, const QList<int> &followUpsMs, int pollMs)
{
    m_debounce.setInterval(debounceMs);
    m_followUps = followUpsMs;
    const bool polling = m_poll.isActive();
    m_poll.setInterval(pollMs);
    if (polling)
        m_poll.start();
}

int MidiWatcher::checksForTest() const
{
    return m_checks;
}
