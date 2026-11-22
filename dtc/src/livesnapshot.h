/*
  DMX Total Control
  livesnapshot.h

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

#ifndef LIVESNAPSHOT_H
#define LIVESNAPSHOT_H

#include <QObject>
#include <QByteArray>
#include <QJsonObject>
#include <QHash>
#include <QString>

#include <functional>

class DtcCore;
class QTimer;
class LiveSnapshotWriter;

/**
 * Parte 2 · 2 «Tras un cierre inesperado»: the live snapshot («foto del
 * directo»), what plays and at what level, kept on the disk so that a
 * program that closed unexpectedly can bring it back (LiveResume).
 *
 * Every second (a timer of the window's thread, never the master timer) it
 * is built again from the objects that own the live state and compared
 * with the last one written: written only when it changed, and once a
 * minute anyway (its time tells, within a minute, when the program
 * stopped). A writer thread «dtc-live-writer» writes it into one of two
 * files <folder>/live-a.dtc and live-b.dtc in turn (an odd number in a,
 * an even one in b), each "DTC-LIVE 1 <seq> <bytes> <sha1>\n" and the JSON:
 * a write cut halfway leaves the other one whole.
 *
 * Off unless main() (the program that holds the single-instance lock) or a
 * test turns it on. While the program asks what to do after a crash
 * (setHeld), nothing is written: the snapshot of the crash stays on the
 * disk until the question ends. A new session numbers on from the highest
 * number it read. Both files go only at the real end of the program (end():
 * ~DtcCore), never before: closed by Windows or by a fault on the way out,
 * the last one is still there.
 *
 * Never in it: the programmer, identify and highlight, flashes held (and
 * what a flash started), parks (they are in the show), the remote PIN,
 * anything of GDTF-Share. While «Parar todo» fades it out, nothing plays.
 * The arming of the special effects is only information (no code that can
 * arm reads it).
 */
class LiveSnapshot : public QObject
{
    Q_OBJECT

    /** On: built every second and written when it changes */
    Q_PROPERTY(bool enabled READ enabled NOTIFY enabledChanged)
    /** Ten writes in a row failed (a full disk, no access): the health pilot
     *  reads it; back to false at the next good write */
    Q_PROPERTY(bool writeFailed READ writeFailed NOTIFY writeFailedChanged)

public:
    /** The format of the payload ("format") and of the header */
    static constexpr int kFormat = 1;
    /** A snapshot is written again after this long without a change, ms */
    static constexpr int kKeepAliveMs = 60000;
    /** The writer is held at the start this long at most when no question
     *  is asked (LiveResume::offer), ms */
    static constexpr int kStartHoldMs = 120000;

    explicit LiveSnapshot(DtcCore *core, QObject *parent = nullptr);
    ~LiveSnapshot();

    /** The folder of the program: <AppLocalData>/live */
    static QString defaultFolder();

    /** On in $folder (empty: defaultFolder()), made if needed. What a
     *  session before left there is read first (previous()), and this one
     *  numbers on from it. When that one has something to bring back, the
     *  writer starts held (setHeld): the question after the crash
     *  (LiveResume::offer) keeps it so, setHeld(false) lets it write (at the
     *  latest kStartHoldMs after). Off: nothing more is built or written
     *  (the files stay) */
    void setEnabled(bool enabled, const QString &folder = QString());
    bool enabled() const { return m_enabled; }
    QString folder() const { return m_folder; }

    /** What the session before left (read by setEnabled), empty when none */
    QJsonObject previous() const { return m_previous; }
    /** Its number (0 when none) */
    quint64 previousSeq() const { return m_previousSeq; }

    /** What plays now, as written (without takenAt) */
    QJsonObject build();
    /** Built and written when it changed (the timer; tests call it) */
    void tick();

    /** Nothing is written while held (the question after a crash stands) */
    void setHeld(bool held);
    bool held() const { return m_held; }

    /** Before a show is opened or a new one made: what waits to be written
     *  is dropped and, unless held, a snapshot where nothing plays (of the
     *  show $showPath being opened, "" untitled) is written before this
     *  returns (the writer is waited for, 500 ms at most). So a crash while
     *  opening B never offers to bring back what A played */
    void invalidate(const QString &showPath);

    /** The program closes: nothing more is built (the last one stays) */
    void stop();
    /** The real end of the program: the writer ends, both files go (a
     *  clean exit offers nothing). Not with simulateCrashForTest */
    void end();

    bool writeFailed() const { return m_writeFailed; }
    /** Waits (at most $ms) until what was handed to the writer is written */
    bool waitForWriter(int ms = 2000);

    /** A slot file: its header and its payload */
    static QByteArray encode(quint64 seq, const QByteArray &payload);
    /** The payload of a slot file, when its header, its length and its
     *  SHA-1 are right ($seq: its number; *headerSeq the number of a header
     *  that could be read, even when the rest is wrong) */
    static bool decode(const QByteArray &file, quint64 *seq, QByteArray *payload, quint64 *headerSeq = nullptr);
    /** What a folder holds */
    struct Read
    {
        /** a slot whole, with format 1 */
        bool valid = false;
        quint64 seq = 0;
        /** the highest number of a header read, whole or not */
        quint64 highestSeq = 0;
        QJsonObject snapshot;
        /** live-a.dtc or live-b.dtc */
        QString slot;
    };
    /** The whole slot with the highest number (a newer format is never
     *  half-read: ignored) */
    static Read read(const QString &folder);
    /** The two slot files of $folder */
    static QStringList slotFiles(const QString &folder);
    /** Something played in $snapshot: a scene or cuelist of a group, a
     *  function or cuelist of no group, a scene a fader held up (not the
     *  grand master, a mixer or the show stop alone) */
    static bool playsSomething(const QJsonObject &snapshot);

    /** Tests: the clock (ms since 1970) */
    void setClockForTest(const std::function<qint64()> &now);
    /** Tests: each write waits $ms first (a slow disk) */
    void setWriteDelayForTest(int ms);
    /** Tests: how many files the writer wrote */
    int writesForTest() const;
    /** Tests: the next write fails (a disk that refuses it: an antivirus
     *  that holds the file) */
    void failNextWriteForTest();
    /** Tests: a crash: end() leaves the files */
    void simulateCrashForTest() { m_keepFiles = true; }

signals:
    void enabledChanged();
    void writeFailedChanged();
    /** A snapshot was handed to the writer ($seq) */
    void written(quint64 seq);

private slots:
    void slotFileChanged();

private:
    qint64 now() const;
    /** The payload as bytes, to compare and to write */
    static QByteArray serialize(const QJsonObject &payload);
    /** Write $payload with the next number (takenAt added) */
    void write(QJsonObject payload, bool wait);
    /** Where a super scene would have started had it never paused (its
     *  last one when this one is within a second of it) */
    qint64 steadyOrigin(quint32 fid, qint64 origin);
    /** The failures of the writer: told once at 10 in a row */
    void checkFailures();

private:
    DtcCore *m_core;
    bool m_enabled = false;
    bool m_held = false;
    bool m_keepFiles = false;
    QString m_folder;
    QTimer *m_timer;
    QTimer *m_startHold;
    LiveSnapshotWriter *m_writer = nullptr;
    QJsonObject m_previous;
    quint64 m_previousSeq = 0;
    quint64 m_seq = 0;
    QString m_session;
    /** The last payload written (without takenAt) and when */
    QByteArray m_last;
    qint64 m_lastAt = 0;
    /** The wall clock of the clock of the SHOW timers at 0 */
    qint64 m_epochAtSurfaceClock = 0;
    /** The show as last loaded or saved here */
    QString m_statPath;
    qint64 m_fileSize = -1;
    qint64 m_fileModified = -1;
    /** When the show stop was put (ms since 1970), 0 while it is off */
    qint64 m_showStopAt = 0;
    /** Where each running super scene would have started */
    QHash<quint32, qint64> m_origins;
    std::function<qint64()> m_clock;
    bool m_writeFailed = false;
};

#endif
