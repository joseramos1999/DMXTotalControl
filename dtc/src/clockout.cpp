/*
  DMX Total Control
  clockout.cpp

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

#include <QElapsedTimer>
#include <QSet>

#include <cmath>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "mastertimer.h"
#include "clockout.h"

#define KPulses 24
// (midiprotocol.h)
#define KMidiClock 0xF8
#define KMidiStart 0xFA

ClockPulses::Step ClockPulses::advance(double ms, double beat, double bpm, double origin)
{
    Step step;
    const bool one = m_running && origin != m_origin;
    if (m_running == false || one || std::abs(beat - m_at) > 1.0)
    {
        m_running = true;
        m_origin = origin;
        m_at = beat;
        m_pulse = qint64(std::floor(beat * KPulses));
        step.start = one;
        step.lost = one == false;
        step.pulses = one ? 1 : 0;
        return step;
    }

    const double faster = qBound(-0.25, (beat - m_at) * 2.0, 0.25);
    // (a thread that slept long: a few pulses at most, the rest little by little)
    m_at += qMin(ms, 50.0) * bpm / 60000.0 * (1.0 + faster);
    for (; double(m_pulse + 1) <= m_at * KPulses; step.pulses++)
    {
        m_pulse++;
        if (m_pulse % KPulses == 0 && (m_pulse / KPulses - qRound64(origin)) % 4 == 0)
            step.bar = step.pulses;
    }
    return step;
}

ClockOut::ClockOut(MasterTimer *timer, QObject *parent)
    : QThread(parent)
    , m_timer(timer)
{
}

ClockOut::~ClockOut()
{
    setTargets({});
}

void ClockOut::setTargets(const QHash<quint32, QObject *> &targets)
{
    {
        QMutexLocker locker(&m_mutex);
        m_targets = targets;
    }
    if (targets.isEmpty())
    {
        requestInterruption();
        wait();
    }
    else if (isRunning() == false)
    {
        start(QThread::TimeCriticalPriority);
    }
}

bool ClockOut::sendsTo(quint32 universe) const
{
    QMutexLocker locker(&m_mutex);
    return m_targets.contains(universe);
}

void ClockOut::run()
{
    ClockPulses pulses;
    // (those that got their Start)
    QSet<quint32> started;
    QElapsedTimer clock;
    clock.start();
    double beats = -1.0;
    double read = 0.0, last = 0.0;
#ifdef Q_OS_WIN
    // (Windows 11 makes a plain wait of 1 ms last 15 when the window is
    // covered: the timer of mastertimer-win32.cpp)
    const HANDLE timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
#endif
    while (isInterruptionRequested() == false)
    {
#ifdef Q_OS_WIN
        LARGE_INTEGER due;
        due.QuadPart = -10000;
        if (timer != NULL && SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE))
            WaitForSingleObject(timer, INFINITE);
        else
#endif
            msleep(1);
        const double now = double(clock.nsecsElapsed()) / 1e6;
        const double bpm = m_timer->bpm();
        // (the beat clock of the show moves at each frame: in between it goes on)
        const double position = m_timer->beatPosition();
        if (position != beats)
        {
            beats = position;
            read = now;
        }
        const ClockPulses::Step step = pulses.advance(now - last, beats + (now - read) * bpm / 60000.0,
                                                      bpm, m_timer->beatOrigin());
        last = now;
        if (step.lost)
            started.clear();
        if (step.pulses == 0)
            continue;

        m_mutex.lock();
        const QHash<quint32, QObject *> targets = m_targets;
        m_mutex.unlock();
        started.removeIf([&targets](quint32 universe) { return targets.contains(universe) == false; });
        for (auto it = targets.cbegin(); it != targets.cend(); ++it)
        {
            const auto send = [&it](int message) {
                QMetaObject::invokeMethod(it.value(), "sendRealtime", Qt::DirectConnection,
                                          Q_ARG(quint32, it.key()), Q_ARG(int, message));
            };
            for (int i = 0; i < step.pulses; i++)
            {
                if ((step.start && i == 0) || (i == step.bar && started.contains(it.key()) == false))
                {
                    send(KMidiStart);
                    started.insert(it.key());
                }
                send(KMidiClock);
            }
        }
    }
#ifdef Q_OS_WIN
    if (timer != NULL)
        CloseHandle(timer);
#endif
}
