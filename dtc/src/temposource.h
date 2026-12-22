/*
  DMX Total Control
  temposource.h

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

#ifndef TEMPOSOURCE_H
#define TEMPOSOURCE_H

#include <QElapsedTimer>
#include <QVariantList>
#include <QObject>
#include <QTimer>
#include <QList>

#include <atomic>

class DriveControl;
class QTcpServer;
class ClockOut;
class QTcpSocket;
class Doc;

/**
 * Where the tempo of the show comes from: by hand ("tap": the TAP, the BPM,
 * the cues), from the music of the audio input ("audio"), from a MIDI clock
 * ("midi", of any device that is on) or from a DJ program on the network
 * ("os2l"). The beat clock of the show goes on by itself at the last tempo:
 * the beats of the source only put it on them, so nothing stops when they do.
 *
 * It is a setting of the computer, not of the show.
 */
class TempoSource : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString source READ source WRITE setSource NOTIFY changed)
    /** Its beats come */
    Q_PROPERTY(bool locked READ locked NOTIFY changed)
    /** The tempo stays as it is, whatever the source does */
    Q_PROPERTY(bool held READ held WRITE setHeld NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)

public:
    TempoSource(Doc *doc, DriveControl *drive, QObject *parent = nullptr);

    /** { id, name } of each one */
    Q_INVOKABLE QVariantList sources() const;
    QString source() const;
    void setSource(const QString &source);

    bool locked() const;
    bool held() const;
    void setHeld(bool held);
    /** The tempo was changed by hand: it stays there */
    void hold();
    QString status() const;

    /** The show at twice or at half the tempo, also of the source */
    Q_INVOKABLE void scale(bool twice);
    /** The beats of the show half a beat further on */
    Q_INVOKABLE void halfBeat();

    /** Send the tempo as a MIDI clock to the devices of these universes
     *  ($targets: the plugin of each one) */
    void sendClockTo(const QHash<quint32, QObject *> &targets);

    /** The port the DJ program connects to (0: not listening) */
    quint16 port() const;

    /** A beat of the source now, with its tempo (0: it says none). Any thread */
    void beat(double bpm);
    /** The tempo of a beat that came at $at (ns, of one clock) */
    void heard(qint64 at, double bpm);

signals:
    void changed();

private slots:
    void slotInputValueChanged(quint32 universe, quint32 channel, uchar value, const QString &key);

private:
    void listen();
    void readBeats(QTcpSocket *socket);

private:
    Doc *m_doc;
    DriveControl *m_drive;
    ClockOut *m_clockOut;
    QString m_source;
    bool m_locked = false;
    /** Of the source to the show: 2 is twice as fast */
    double m_factor = 1.0;
    /** The times of its last beats (ns) */
    QList<qint64> m_times;
    /** Runs out when they stop */
    QTimer m_lost;
    QElapsedTimer m_clock;
    QTcpServer *m_server = nullptr;

    // shared with the threads the beats come in
    std::atomic<bool> m_held;
    std::atomic<bool> m_midi;
    std::atomic<int> m_count;
    /** Only each second (fourth…) beat of the source is one of the show */
    std::atomic<int> m_every;
    /** Where in the beat of the show those of the source are: 0 or 0.5 */
    std::atomic<double> m_phase;
};

#endif
