/*
  DMX Total Control
  visualizerlink.h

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

#ifndef VISUALIZERLINK_H
#define VISUALIZERLINK_H

#include <QObject>
#include <QByteArray>
#include <QElapsedTimer>
#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVector>

#include <functional>

class QLocalSocket;
class QTimer;
class QUdpSocket;
class Doc;

/** The pipe of the link: fixed, so that a visualizer DMX Total Control
 *  started stays its own after a restart of DMX Total Control */
#define KVisualizerPipe     QStringLiteral("dmxtotalcontrol-3d")
/** The port of sACN (E1.31) */
#define KVisualizerSacnPort quint16(5568)
/** The sACN priority of the link: above the 100 of an ordinary output, so
 *  that the visualizer takes the link and drops an E1.31 output of the same
 *  universes without mixing them */
#define KVisualizerPriority quint8(150)

/**
 * «Visualizador 3D» (ola 1): the 3D visualizer, a program of its own (its
 * own project and installer), opened from here and fed with the DMX output
 * of this computer.
 *
 * - open(): connects to its local control API (a named pipe, JSON lines; it
 *   exists only when the visualizer runs with --control), starting the
 *   program first when nothing answers there; "hello" says what it can do.
 * - Linked: the frames the universes send (InputOutputMap::universeWritten,
 *   after the grand master, the parks and the swaps; with Blackout, the
 *   frame without light the outputs get) go as sACN, only to this computer
 *   (127.0.0.1): DMX Total Control's universe 1 = sACN 1, priority 150. On
 *   change (at most 40 a second) and each second; three «stream terminated»
 *   packets when it stops. Whatever «Salidas» says: no output is taken.
 * - The show: its file (saved), or the visualizer's project beside it (the
 *   same name with .mvr, where the visualizer saves one made from it), is
 *   opened there when the link starts, when another show is opened here and
 *   when asked (openShow). Never over unsaved changes of the visualizer: it
 *   refuses, and says why here.
 *
 * Nothing here writes the show, nor sends anything to the network.
 */
class VisualizerLink : public QObject
{
    Q_OBJECT

    /** "off", "starting" (the program starting, or connecting), "linked",
     *  "lost" (the connection broke: trying again for some seconds) */
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    /** Its program is on this computer (the one chosen in Options, else the
     *  installed one) */
    Q_PROPERTY(bool available READ available NOTIFY programChanged)
    /** That program (native separators); empty: none */
    Q_PROPERTY(QString program READ program NOTIFY programChanged)
    /** The program chosen in Options (empty: the installed one); it may not
     *  be there any more */
    Q_PROPERTY(QString chosenProgram READ chosenProgram NOTIFY programChanged)
    /** The installed one (its installer's entry); empty: not installed */
    Q_PROPERTY(QString installedProgram READ installedProgram NOTIFY programChanged)
    /** The folder for «Elegir…» */
    Q_PROPERTY(QUrl programFolder READ programFolder NOTIFY programChanged)
    /** What the visualizer has open, as it names it (empty: not known) */
    Q_PROPERTY(QString projectName READ projectName NOTIFY projectChanged)
    /** The universes it gets now (0: not linked) */
    Q_PROPERTY(int universes READ universes NOTIFY stateChanged)

public:
    explicit VisualizerLink(Doc *doc, QObject *parent = nullptr);
    ~VisualizerLink() override;

    QString state() const;
    bool available() const { return m_program.isEmpty() == false; }
    QString program() const { return m_program; }
    QString chosenProgram() const;
    QString installedProgram() const { return m_installed; }
    QUrl programFolder() const;
    QString projectName() const { return m_projectName; }
    int universes() const;

    /** The button: links (starting the program when nothing answers), then
     *  the show opens there. Linked: nothing */
    Q_INVOKABLE void open();
    /** The show of DMX Total Control in the visualizer (its saved file, or
     *  its .mvr); said when it can't */
    Q_INVOKABLE void openShow();
    /** openShow opens the show's own file (no .mvr beside it): what is saved
     *  here is what it shows there */
    Q_INVOKABLE bool opensShowFile() const;
    /** No more DMX, the connection closed; the visualizer stays open */
    Q_INVOKABLE void unlink();
    /** Options: the program chosen by hand (an .exe), or none (empty URL:
     *  the installed one) */
    Q_INVOKABLE void chooseProgram(const QUrl &file);
    /** Looks for the program again (installed or removed meanwhile) */
    Q_INVOKABLE void refreshProgram();

    /** DtcCore: the show's file (empty: untitled) */
    void setShowFile(const QString &path);
    /** DtcCore: a show was opened (it goes to the visualizer when linked) */
    void showOpened();

    /** The project the visualizer opens for $show: the .mvr beside it with
     *  its name, when there is one, else the show itself */
    static QString projectFor(const QString &show);
    /** The arguments that start the visualizer with its control API on $pipe */
    static QStringList launchArguments(const QString &pipe);
    /** An installer's "DisplayIcon" value ("C:\…\x.exe",0) → the program */
    static QString programFromIcon(const QString &value);
    /** One sACN (E1.31) data packet: 512 slots ($dmx filled with zeros or
     *  cut), $options 0x40: stream terminated */
    static QByteArray sacnPacket(quint16 universe, const QByteArray &dmx, quint8 sequence, quint8 priority,
                                 const QByteArray &cid, const QString &source, quint8 options = 0);
    /** The sACN source name of the link */
    static QString sourceName();

    /* the tests */
    void setPipeName(const QString &name) { m_pipe = name; }
    void setSacnPort(quint16 port) { m_port = port; }
    /** What starts a program (never QProcess in the tests) */
    void setLauncher(std::function<bool(const QString &, const QStringList &)> launcher);
    /** Where the installed program is looked for (the registry) */
    void setInstalledLookup(std::function<QString()> lookup);
    /** The CID of this computer (16 bytes, kept) */
    QByteArray cid() const { return m_cid; }
    /** How long it waits for the program to answer, ms */
    void setStartTimeout(int ms) { m_startMs = ms; }
    /** How long a lost connection is tried again, ms */
    void setLostTimeout(int ms) { m_lostMs = ms; }
    /** What every link made from then on starts (instead of QProcess),
     *  finds installed (instead of the registry) and talks to (instead of
     *  KVisualizerPipe): the test run sets them first, so no core of a test
     *  ever reaches the real program. Empty: the real ones */
    static void setDefaultsForTest(std::function<bool(const QString &, const QStringList &)> launcher,
                                   std::function<QString()> installedLookup, const QString &pipe);

signals:
    void stateChanged();
    void programChanged();
    void projectChanged();
    /** A text for the user (a toast); isError: red */
    void notice(const QString &text, bool isError);

private slots:
    void slotUniverseWritten(quint32 universe, const QByteArray &data);
    void slotBlackoutChanged(bool blackout);
    void slotUniverseAdded(quint32 universe);

private:
    enum State { Off, Starting, Linked, Lost };
    typedef std::function<void(bool ok, const QJsonObject &result, const QString &code, const QString &message)> Answer;

    void setState(State state);
    void tryConnect();
    void connected();
    void connectFailed();
    void disconnected();
    void readAnswers();
    void request(const QString &op, const QJsonObject &args, Answer answer, int timeoutMs = 10000);
    void failPending(const QString &code, const QString &message);
    void linked(const QJsonObject &hello);
    void sendShow(bool automatic);
    void setProjectName(const QString &name);

    void startFeed();
    void stopFeed();
    void feedTick();
    void storeFrame(int universe, const QByteArray &data);
    void sendUniverse(int universe, quint8 options);
    void fitUniverses();

    static QString registryProgram();
    QString findInstalled() const;

private:
    Doc *m_doc;
    State m_state = Off;
    QString m_pipe = KVisualizerPipe;
    quint16 m_port = KVisualizerSacnPort;
    QString m_program;
    QString m_installed;
    QString m_showFile;
    QString m_projectName;
    std::function<bool(const QString &, const QStringList &)> m_launcher;
    std::function<QString()> m_installedLookup;

    /* the connection */
    QLocalSocket *m_socket = nullptr;
    QTimer *m_retryTimer = nullptr;
    QElapsedTimer m_tries;
    int m_startMs = 30000;
    int m_lostMs = 5000;
    bool m_launched = false;
    bool m_closing = false;
    /** A show opened while the connection was lost: it goes once linked again */
    bool m_showWhileLost = false;
    QByteArray m_buffer;
    qint64 m_nextId = 1;
    struct Pending
    {
        QString op;
        Answer answer;
    };
    QHash<qint64, Pending> m_pending;

    /* the DMX */
    QUdpSocket *m_udp = nullptr;
    QTimer *m_feedTimer = nullptr;
    QElapsedTimer m_clock;
    bool m_feeding = false;
    QByteArray m_cid;
    QVector<QByteArray> m_frames;
    QVector<bool> m_dirty;
    /** With Blackout: its dark frame to compose at the next tick */
    QVector<bool> m_darkDue;
    QVector<qint64> m_sentAt;
    QVector<quint8> m_sequence;
};

#endif
