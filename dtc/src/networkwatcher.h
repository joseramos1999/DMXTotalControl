/*
  DMX Total Control
  networkwatcher.h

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

#ifndef NETWORKWATCHER_H
#define NETWORKWATCHER_H

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QThreadPool>
#include <QHash>
#include <QSet>
#include <QStringList>

#include <functional>

class Doc;
class InputPatch;
class QLCIOPlugin;

/** The property of a plugin whose lines are the IPv4 addresses of this
 *  computer (Art-Net, sACN, OSC): IOManager::markLinesByName(plugin, true) */
#define KPluginNetworkLines "networkLines"

/**
 * The network cards of this computer, for the universes and controllers
 * that use them (Art-Net, sACN and OSC lines are its IPv4 addresses).
 *
 * Every 3 s, and only while some patch uses a network line that isn't the
 * loopback (or waits for one), it reads the addresses of this computer in a
 * worker thread (QNetworkInterface::allInterfaces() can take tens of ms with
 * many virtual adapters): snapshot(). It never asks a plugin for its lines on
 * its timer; which addresses are in use it reads from the patches
 * (lineName(), lineGone()).
 *
 * When an address a patch waits for appears (a show opened without that
 * card, its cable plugged in later), that plugin lists its lines once and is
 * told its configuration changed (queued, never from inside its listing):
 * the engine finds each patch's line by its name, and the universes come
 * back by themselves, as the DMX USB interfaces do. An address that goes
 * stays a line of its plugin (its lines never change their number in a
 * session): what is gone is told by snapshot(), for the health pilot and the
 * setup check.
 */
class NetworkWatcher : public QObject
{
    Q_OBJECT

public:
    /** An IPv4 address of this computer */
    struct Address
    {
        QString ip;
        /** Its interface: the system's name for it (stable) and the one
         *  people see («Ethernet 2») */
        QString interfaceId;
        QString interfaceName;
        /** The interface is up and running (a cable, a network) */
        bool up = false;

        bool operator==(const Address &other) const
        {
            return ip == other.ip && interfaceId == other.interfaceId &&
                   interfaceName == other.interfaceName && up == other.up;
        }
        bool operator!=(const Address &other) const { return !(*this == other); }
    };
    /** The addresses of this computer, sorted by address */
    typedef QList<Address> Snapshot;

    explicit NetworkWatcher(Doc *doc, QObject *parent = nullptr);
    ~NetworkWatcher();

    /** More inputs whose address it watches, besides the ones of the
     *  universes (the DMX inputs mixed in: DmxInputs) */
    void setMoreInputs(std::function<QList<InputPatch *>()> inputs) { m_moreInputs = inputs; }

    /** Whether the lines of $plugin are addresses of this computer */
    static bool isNetworkPlugin(const QLCIOPlugin *plugin);
    /** Whether $name is an address worth watching: IPv4, not the loopback */
    static bool isWatchable(const QString &name);

    /** The addresses at the last reading (empty before the first one) */
    Snapshot snapshot() const;
    bool hasSnapshot() const;
    /** $ip in the snapshot: false when it isn't there */
    bool lookup(const QString &ip, Address *address = nullptr) const;

    /** The addresses the patches use or wait for (outputs, inputs and
     *  feedback of the network plugins), sorted, without the loopback */
    QStringList watchedAddresses() const;
    /** The ones of those a patch waits for (its line was never there) */
    QStringList waitingAddresses() const;
    /** Whether it reads the addresses now (something is watched) */
    bool isWatching() const;

    /** The interface (its id) $ip was last seen on in this session, else
     *  the one a watched $ip was on when this program last saw it on this
     *  computer (the settings: a show opened at a venue whose network gave
     *  the card another address); empty when it was never seen */
    QString interfaceOf(const QString &ip) const;
    /** $ip isn't there, and the interface it was on has another IPv4 address
     *  now (the network gave it another one): that one, for «Use
     *  192.168.18.80» (never used by itself). Empty when $ip is there, or
     *  nothing replaced it */
    QString addressNowOn(const QString &ip) const;

    /** A reading now, also when nothing is watched («Check again», «Rescan»):
     *  an address a patch waits for that is there makes its plugin list its
     *  lines once more */
    void checkNow();

    /** The real reading of the addresses of this computer */
    static Snapshot readInterfaces();

    /** Tests: $reader instead of this computer's addresses, for every watcher,
     *  called on the GUI thread at once (empty: the real reading, in the
     *  worker) */
    static void setReaderForTest(std::function<Snapshot()> reader);
    /** Tests: the time between two readings while something is watched */
    void setIntervalForTest(int ms);
    /** Tests: how many readings it made (the reader called) */
    int readingsForTest() const;

signals:
    /** The snapshot changed: an address came or went, an interface went
     *  up or down */
    void changed();

public slots:
    /** The patches may have changed (IOManager): watching starts or stops,
     *  and a newly watched address is read at once */
    void update();

private slots:
    void tick();

private:
    struct Use
    {
        QLCIOPlugin *plugin;
        QString ip;
        bool waiting;
        bool input;
    };
    /** The network lines of the patches, from the patches only */
    QList<Use> uses() const;
    /** Watching on or off from the patches: true when the set changed */
    bool refreshWatched();
    void read();
    void apply(const Snapshot &snapshot);
    /** Addresses a patch waits for that are there now: their plugin lists
     *  its lines once and is told to reconnect */
    void lookForWaited();

private:
    QPointer<Doc> m_doc;
    std::function<QList<InputPatch *>()> m_moreInputs;
    QTimer m_timer;
    QThreadPool m_pool;
    bool m_reading;
    bool m_watching;
    QStringList m_watched;
    Snapshot m_snapshot;
    bool m_hasSnapshot;
    int m_readings;
    /** Address -> the interface it was last seen on (this session) */
    QHash<QString, QString> m_seenOn;
    /** The same for the watched addresses, kept in the settings for the
     *  next starts ("ip=interface id", newest first) */
    QStringList m_remembered;
    /** The watched addresses seen now, kept for the next starts */
    void remember(const Snapshot &snapshot);
    /** "plugin|address" a patch waited for, listed again since it appeared */
    QSet<QString> m_relisted;
};

#endif
