/*
  DMX Total Control
  dmxinputs.h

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

#ifndef DMXINPUTS_H
#define DMXINPUTS_H

#include <QVariantList>
#include <QByteArray>
#include <QObject>
#include <QTimer>
#include <QMap>

class QXmlStreamReader;
class QXmlStreamWriter;
class QLCIOPlugin;
class InputPatch;
class DtcCore;

#define KXMLDTCDmxInputs QStringLiteral("DmxInputs")

/**
 * The DMX of another desk or program (Art-Net, sACN, a DMX USB interface with
 * an input) mixed with what each universe plays (InputLayer, universe.h): the
 * highest wins in the whole universe, or what comes in rules on some fixtures.
 * Saved in the show, one for each universe. What came last stays when it is
 * lost, and it is said (the health pilot). Stop all takes it out.
 */
class DmxInputs : public QObject
{
    Q_OBJECT

    /** Mixed in, all of them (it is when a show opens) */
    Q_PROPERTY(bool on READ on WRITE setOn NOTIFY changed)
    /** [{ universe (from 0), plugin, name, kind "artnet", "sacn" or "usb",
     *  number (its universe on the network), rules, fixtures, state "ok",
     *  "waiting" (nothing came yet), "lost" (nothing for 5 s), "gone" (its
     *  card or interface), "busy" (a USB interface that can't be opened: an
     *  output uses it) or "loop" (it is an output of this program: not
     *  mixed) }] */
    Q_PROPERTY(QVariantList inputs READ inputs NOTIFY changed)

public:
    explicit DmxInputs(DtcCore *core, QObject *parent = nullptr);
    ~DmxInputs() override;

    /** Without a packet for longer: lost */
    static const int KLostMs = 5000;

    bool any() const { return m_inputs.isEmpty() == false; }
    bool on() const { return m_on && any(); }
    void setOn(bool on, int fadeMs = 0);
    /** Something that comes in is in the lights now */
    bool live() const;
    QVariantList inputs() const;
    /** The universes whose input is mixed in and came, and doesn't any more
     *  (a USB interface doesn't tell when its cable goes) */
    QList<int> lost() const;
    /** The fixtures each one rules on, by its universe; and those of $back
     *  again, as they were in $lists (PatchHistory) */
    QHash<int, QList<quint32>> ruled() const;
    void ruleAgain(const QHash<int, QList<quint32>> &lists, const QSet<quint32> &back);
    QList<InputPatch *> patches() const;

    /** What can come in: [{ key, plugin, line, name, kind }] */
    Q_INVOKABLE QVariantList sources() const;
    /** The fixtures with channels in $universe: [{ id, name, address }] */
    Q_INVOKABLE QVariantList fixturesOf(int universe) const;
    /** The input of $universe: { plugin, line, number, rules, fixtures }; a
     *  line of -1: the source it has, that isn't here now.
     *  @return false: it isn't one of sources() */
    Q_INVOKABLE bool setInput(int universe, const QVariantMap &input);
    Q_INVOKABLE void clearInput(int universe);
    /** «Use 192.168.18.80» (IOManager::useNetworkAddress), for the inputs.
     *  @return true: one moved */
    Q_INVOKABLE bool useNetworkAddress(const QString &from, const QString &to);

    void clear();
    void saveXML(QXmlStreamWriter *doc) const;
    void loadXML(QXmlStreamReader &root);

public slots:
    /** How each one is now (every half a second by itself) */
    void check();

signals:
    void changed();

private slots:
    void slotValue(quint32 universe, quint32 channel, uchar value);
    void slotPluginChanged(const QString &plugin);
    void slotFixtureRemoved(quint32 id);
    /** The channels of the fixtures it rules on */
    void slotFixturesChanged();

private:
    struct Input
    {
        QString plugin;
        /** The name of its line */
        QString name;
        QString kind;
        int number = 0;
        bool rules = false;
        QList<quint32> fixtures;

        /** Null: its plugin isn't here */
        InputPatch *patch = nullptr;
        QByteArray values = QByteArray(512, char(0));
        QByteArray mask;
        /** Something came since it was set; the values are of before it was
         *  opened again, until something comes */
        bool received = false;
        bool stale = false;
        /** To give to the universe */
        bool dirty = false;
        QString state;
    };

    QString kindOf(const QLCIOPlugin *plugin) const;
    /** Opens the line $line of its plugin (-1: the one of its name) */
    void open(int universe, Input &input, int line = -1);
    QString stateOf(int universe, const Input &input) const;
    bool isLoop(const Input &input) const;
    QByteArray maskOf(int universe, const Input &input) const;
    void push(int universe, Input &input);
    /** The timers only while there is an input */
    void follow();

    DtcCore *m_core;
    QMap<int, Input> m_inputs;
    bool m_on = true;
    int m_fadeMs = 0;
    QTimer m_flush;
    QTimer m_check;
};

#endif
