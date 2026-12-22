/*
  DMX Total Control
  clockout.h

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

#ifndef CLOCKOUT_H
#define CLOCKOUT_H

#include <QThread>
#include <QMutex>
#include <QHash>

class MasterTimer;

/** The pulses of a MIDI clock (24 a beat) as the beat clock of the show goes.
 *  When that one moves (the TAP) they go up to a quarter faster or slower
 *  until they are on it again: none is lost and none comes in a burst */
class ClockPulses
{
public:
    struct Step
    {
        /** «On the 1»: the first pulse is the first beat of the music */
        bool start = false;
        int pulses = 0;
        /** The one (0…) on the first beat of a bar of four, or -1 */
        int bar = -1;
        /** The beat jumped (the computer slept): those that follow aren't on it */
        bool lost = false;
    };

    /** $ms after the last time: the show is at $beat now, at $bpm, and counts
     *  from $origin (MasterTimer::beatOrigin) */
    Step advance(double ms, double beat, double bpm, double origin);

private:
    bool m_running = false;
    double m_at = 0.0;
    double m_origin = 0.0;
    /** The last one, counted from the beat 0 of the show */
    qint64 m_pulse = 0;
};

/** Sends the tempo of the show as a MIDI clock to other programs and devices.
 *  Its own thread: a pulse each 20 ms or so, too fine for the frames */
class ClockOut final : public QThread
{
    Q_OBJECT

public:
    explicit ClockOut(MasterTimer *timer, QObject *parent = nullptr);
    ~ClockOut() override;

    /** The universes whose device gets it, with the plugin of each one. Each
     *  new one gets a Start at the next first beat of a bar */
    void setTargets(const QHash<quint32, QObject *> &targets);
    /** Any thread */
    bool sendsTo(quint32 universe) const;

protected:
    void run() override;

private:
    MasterTimer *m_timer;
    mutable QMutex m_mutex;
    QHash<quint32, QObject *> m_targets;
};

#endif
