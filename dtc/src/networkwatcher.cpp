/*
  DMX Total Control
  networkwatcher.cpp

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

#include <QNetworkInterface>
#include <QHostAddress>
#include <QSettings>
#include <QDebug>

#include <algorithm>

#include "networkwatcher.h"
#include "sessionlog.h"
#include "inputoutputmap.h"
#include "outputpatch.h"
#include "inputpatch.h"
#include "qlcioplugin.h"
#include "doc.h"

/** Between two readings while something is watched */
static const int KReadIntervalMs = 3000;
/** The settings: the card each watched address was on ("ip=interface id",
 *  newest first), for the next starts; at most this many */
static const char *KCardsKey = "network/cards";
static const int KCardsKept = 32;

/** The reader of the tests (empty: the real one) */
static std::function<NetworkWatcher::Snapshot()> s_testReader;

NetworkWatcher::NetworkWatcher(Doc *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
    , m_reading(false)
    , m_watching(false)
    , m_hasSnapshot(false)
    , m_readings(0)
{
    // (one reading at a time)
    m_pool.setMaxThreadCount(1);
    // the cards of the addresses of the shows, seen on earlier starts
    m_remembered = QSettings().value(KCardsKey).toStringList();
    // the timer only looks at the patches (no plugin, no network card) and
    // reads the addresses when something is watched
    m_timer.setInterval(KReadIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &NetworkWatcher::tick);
    m_timer.start();
    // (the patches of the start, once the event loop runs)
    QTimer::singleShot(0, this, &NetworkWatcher::update);
}

NetworkWatcher::~NetworkWatcher()
{
    m_timer.stop();
    // a reading still running posts its result to this object: it ends
    // while the object is still whole (the result is dropped with it)
    m_pool.waitForDone();
}

bool NetworkWatcher::isNetworkPlugin(const QLCIOPlugin *plugin)
{
    return plugin != nullptr && plugin->property(KPluginNetworkLines).toBool();
}

bool NetworkWatcher::isWatchable(const QString &name)
{
    const QHostAddress address(name);
    return address.protocol() == QAbstractSocket::IPv4Protocol && address.isLoopback() == false;
}

NetworkWatcher::Snapshot NetworkWatcher::snapshot() const
{
    return m_snapshot;
}

bool NetworkWatcher::hasSnapshot() const
{
    return m_hasSnapshot;
}

bool NetworkWatcher::lookup(const QString &ip, Address *address) const
{
    for (const Address &a : m_snapshot)
    {
        if (a.ip == ip)
        {
            if (address != nullptr)
                *address = a;
            return true;
        }
    }
    return false;
}

QList<NetworkWatcher::Use> NetworkWatcher::uses() const
{
    QList<Use> list;
    if (m_doc.isNull())
        return list;

    InputOutputMap *io = m_doc->inputOutputMap();
    auto addOutput = [&list](OutputPatch *patch) {
        if (patch == nullptr || isNetworkPlugin(patch->plugin()) == false || isWatchable(patch->lineName()) == false)
            return;
        list.append({ patch->plugin(), patch->lineName(), patch->lineGone(), false });
    };
    QList<InputPatch *> inputs;
    if (m_moreInputs)
        inputs = m_moreInputs();
    for (quint32 u = 0; u < io->universesCount(); u++)
    {
        for (int i = 0; i < io->outputPatchesCount(u); i++)
            addOutput(io->outputPatch(u, i));
        addOutput(io->feedbackPatch(u));
        inputs.append(io->inputPatch(u));
    }
    for (InputPatch *input : std::as_const(inputs))
        if (input != nullptr && isNetworkPlugin(input->plugin()) && isWatchable(input->lineName()))
            list.append({ input->plugin(), input->lineName(), input->lineGone(), true });
    return list;
}

QStringList NetworkWatcher::watchedAddresses() const
{
    QStringList list;
    for (const Use &use : uses())
    {
        if (list.contains(use.ip) == false)
            list.append(use.ip);
    }
    std::sort(list.begin(), list.end());
    return list;
}

QStringList NetworkWatcher::waitingAddresses() const
{
    QStringList list;
    for (const Use &use : uses())
    {
        if (use.waiting && list.contains(use.ip) == false)
            list.append(use.ip);
    }
    std::sort(list.begin(), list.end());
    return list;
}

bool NetworkWatcher::isWatching() const
{
    return m_watching;
}

QString NetworkWatcher::interfaceOf(const QString &ip) const
{
    const QString seen = m_seenOn.value(ip);
    if (seen.isEmpty() == false || ip.isEmpty())
        return seen;
    // (not seen in this session: where it was on an earlier start)
    const QString prefix = ip + '=';
    for (const QString &entry : m_remembered)
    {
        if (entry.startsWith(prefix))
            return entry.mid(prefix.size());
    }
    return QString();
}

void NetworkWatcher::remember(const Snapshot &snapshot)
{
    QStringList list = m_remembered;
    for (const QString &ip : std::as_const(m_watched))
    {
        for (const Address &a : snapshot)
        {
            if (a.ip != ip || a.interfaceId.isEmpty())
                continue;
            const QString prefix = ip + '=';
            const QString entry = prefix + a.interfaceId;
            if (list.value(0) == entry)
                break;
            list.erase(std::remove_if(list.begin(), list.end(),
                                      [&prefix](const QString &e) { return e.startsWith(prefix); }), list.end());
            list.prepend(entry);
            break;
        }
    }
    while (list.size() > KCardsKept)
        list.removeLast();
    // (written only when it changed: a reading every 3 s writes nothing)
    if (list != m_remembered)
    {
        m_remembered = list;
        QSettings().setValue(KCardsKey, list);
    }
}

QString NetworkWatcher::addressNowOn(const QString &ip) const
{
    const QString iface = interfaceOf(ip);
    if (iface.isEmpty() || lookup(ip))
        return QString();

    // (an address of its own, given when no network answers, is not one to use)
    const QHostAddress linkLocal(QStringLiteral("169.254.0.0"));
    QString down;
    for (const Address &a : m_snapshot)
    {
        if (a.interfaceId != iface || QHostAddress(a.ip).isInSubnet(linkLocal, 16))
            continue;
        if (a.up)
            return a.ip;
        if (down.isEmpty())
            down = a.ip;
    }
    return down;
}

bool NetworkWatcher::refreshWatched()
{
    const QStringList watched = watchedAddresses();
    const bool watching = watched.isEmpty() == false;
    if (watching != m_watching)
    {
        if (watching)
            qCInfo(lcDtc) << "network: watching" << watched.size() << "address(es) of the outputs and inputs";
        else
            qCInfo(lcDtc) << "network: no output or input on the network to watch";
    }
    m_watching = watching;
    const bool changedSet = watched != m_watched;
    m_watched = watched;
    return changedSet;
}

void NetworkWatcher::update()
{
    // a newly watched address: read now (not in 3 s)
    if (refreshWatched() && m_watching)
        read();
}

void NetworkWatcher::tick()
{
    refreshWatched();
    if (m_watching)
        read();
}

void NetworkWatcher::checkNow()
{
    refreshWatched();
    // (asked: an address a patch waits for that is there makes its plugin
    // list its lines once more)
    m_relisted.clear();
    read();
}

void NetworkWatcher::read()
{
    if (s_testReader)
    {
        m_readings++;
        apply(s_testReader());
        return;
    }
    // (one at a time: the next tick reads again)
    if (m_reading)
        return;
    m_reading = true;
    m_readings++;
    m_pool.start([this]() {
        const Snapshot snapshot = readInterfaces();
        QMetaObject::invokeMethod(this, [this, snapshot]() {
            m_reading = false;
            apply(snapshot);
        }, Qt::QueuedConnection);
    });
}

NetworkWatcher::Snapshot NetworkWatcher::readInterfaces()
{
    Snapshot list;
    const QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &iface : interfaces)
    {
        const bool up = iface.flags().testFlag(QNetworkInterface::IsUp) &&
                        iface.flags().testFlag(QNetworkInterface::IsRunning);
        const QList<QNetworkAddressEntry> entries = iface.addressEntries();
        for (const QNetworkAddressEntry &entry : entries)
        {
            if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol)
                continue;
            Address address;
            address.ip = entry.ip().toString();
            address.interfaceId = iface.name();
            address.interfaceName = iface.humanReadableName();
            address.up = up;
            list.append(address);
        }
    }
    std::sort(list.begin(), list.end(), [](const Address &a, const Address &b) {
        return a.ip != b.ip ? a.ip < b.ip : a.interfaceId < b.interfaceId;
    });
    return list;
}

void NetworkWatcher::apply(const Snapshot &snapshot)
{
    for (const Address &a : snapshot)
        m_seenOn.insert(a.ip, a.interfaceId);
    remember(snapshot);

    const bool differs = m_hasSnapshot == false || snapshot != m_snapshot;
    if (differs && m_hasSnapshot)
    {
        // (what the watched addresses did: the log of the session)
        for (const QString &ip : std::as_const(m_watched))
        {
            Address before, now;
            const bool was = lookup(ip, &before);
            bool is = false;
            for (const Address &a : snapshot)
            {
                if (a.ip == ip)
                {
                    now = a;
                    is = true;
                    break;
                }
            }
            if (was && is == false)
                qCInfo(lcDtc).noquote() << "network:" << ip << "is not on this computer any more";
            else if (was == false && is)
                qCInfo(lcDtc).noquote() << "network:" << ip << "is on this computer again";
            else if (was && is && before.up != now.up)
                qCInfo(lcDtc).noquote() << "network: the card of" << ip << (now.up ? "is connected again" : "lost its connection");
        }
    }
    m_snapshot = snapshot;
    m_hasSnapshot = true;

    lookForWaited();

    if (differs)
        emit changed();
}

void NetworkWatcher::lookForWaited()
{
    QSet<QString> present;
    for (const Address &a : std::as_const(m_snapshot))
        present.insert(a.ip);

    // (one that went: when it comes again, its plugin lists its lines again)
    for (auto it = m_relisted.begin(); it != m_relisted.end();)
    {
        if (present.contains(it->section('|', -1)) == false)
            it = m_relisted.erase(it);
        else
            ++it;
    }

    struct Waited
    {
        QStringList ips;
        bool outputs = false;
        bool inputs = false;
    };
    QHash<QLCIOPlugin *, Waited> waited;
    QSet<QString> fresh;
    for (const Use &use : uses())
    {
        if (use.waiting == false || present.contains(use.ip) == false)
            continue;
        // (once while it is there: listed already, it waits for its next coming)
        const QString key = use.plugin->name() + "|" + use.ip;
        if (m_relisted.contains(key) && fresh.contains(key) == false)
            continue;
        m_relisted.insert(key);
        fresh.insert(key);
        Waited &w = waited[use.plugin];
        if (w.ips.contains(use.ip) == false)
            w.ips.append(use.ip);
        if (use.input)
            w.inputs = true;
        else
            w.outputs = true;
    }

    for (auto it = waited.constBegin(); it != waited.constEnd(); ++it)
    {
        QLCIOPlugin *plugin = it.key();
        // once, now that it is there (the plugin adds it at the end of its lines)
        QStringList lines;
        if (it->outputs)
            lines += plugin->outputs();
        if (it->inputs)
            lines += plugin->inputs();
        bool listed = false;
        for (const QString &ip : it->ips)
            listed = listed || lines.contains(ip);
        if (listed == false)
            continue;
        qCInfo(lcDtc).noquote() << "network:" << it->ips.join(", ") << "came: the patches of" << plugin->name()
                                << "look for their lines again";
        // (queued: the engine reconnects its patches by their names, never
        // from inside the listing of the plugin)
        QMetaObject::invokeMethod(plugin, "configurationChanged", Qt::QueuedConnection);
    }
}

void NetworkWatcher::setReaderForTest(std::function<Snapshot()> reader)
{
    s_testReader = reader;
}

void NetworkWatcher::setIntervalForTest(int ms)
{
    m_timer.setInterval(ms);
}

int NetworkWatcher::readingsForTest() const
{
    return m_readings;
}
