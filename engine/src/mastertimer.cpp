/*
  Q Light Controller Plus
  mastertimer.cpp

  Copyright (C) Heikki Junnila
                Massimo Callegari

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

#include <QDebug>
#include <QSettings>
#include <QMutexLocker>
#include <QThread>
#include <cmath>

#if defined(WIN32) || defined(Q_OS_WIN)
#   include "mastertimer-win32.h"
#else
#   include <unistd.h>
#   include "mastertimer-unix.h"
#endif

#include "inputoutputmap.h"
#include "genericfader.h"
#include "mastertimer.h"
#include "dmxsource.h"
#include "function.h"
#include "universe.h"
#include "doc.h"

#define MASTERTIMER_FREQUENCY "mastertimer/frequency"
#define LATE_TO_BEAT_THRESHOLD 25

/** The timer tick frequency in Hertz */
uint MasterTimer::s_frequency = 50;
uint MasterTimer::s_tick = 20;

//#define DEBUG_MASTERTIMER

#ifdef DEBUG_MASTERTIMER
quint64 ticksCount = 0;
#endif

/*****************************************************************************
 * Initialization
 *****************************************************************************/

MasterTimer::MasterTimer(Doc* doc)
    : QObject(doc)
    , d_ptr(new MasterTimerPrivate(this))
    , m_stopAllFunctions(false)
    , m_ticksDone(0)
    , m_cueSpeed(1.0)
    , m_timecode(-1)
    , m_timecodeFps(0)
    , m_timecodeAt(-1)
#if QT_VERSION < QT_VERSION_CHECK(5, 14, 0)
    , m_dmxSourceListMutex(QMutex::Recursive)
#endif
    , m_beatSourceType(None)
    , m_currentBPM(120)
    , m_beatTimeDuration(500)
    , m_beatRequested(false)
    , m_bpm(120.0)
    , m_beats(0.0)
    , m_externalBeats(0)
    , m_beatTickAt(-1)
    , m_anchorAt(-1)
    , m_anchors(0)
    , m_anchorOne(false)
    , m_anchorPhase(0.0)
    , m_beatOrigin(0.0)
{
    Q_ASSERT(doc != NULL);
    Q_ASSERT(d_ptr != NULL);

    // DMX Total Control: how old the last MIDI timecode is
    m_timecodeClock.start();
    // DMX Total Control: the real time of the beat clock
    m_beatClock.start();
    // DMX Total Control: health counters (the gaps between the live ticks)
    m_healthClock.start();

    QSettings settings;
    QVariant var = settings.value(MASTERTIMER_FREQUENCY);
    if (var.isValid() == true)
        s_frequency = var.toUInt();

    s_tick = uint(double(1000) / double(s_frequency));
}

MasterTimer::~MasterTimer()
{
    if (d_ptr->isRunning() == true)
        stop();

    delete d_ptr;
    d_ptr = NULL;
}

void MasterTimer::start()
{
    Q_ASSERT(d_ptr != NULL);
    // DMX Total Control: the beat clock goes on from its first tick
    m_beatTickAt = -1;
    // DMX Total Control: health counters: the time stopped is no gap (a show
    // load stops and starts the timer), and each start is counted
    m_lastTickNs.store(-1, std::memory_order_relaxed);
    m_starts.fetch_add(1, std::memory_order_relaxed);
    d_ptr->start();
    // DMX Total Control: health counters: a start that didn't make it tick
    // (the system timer refused) leaves only a warning in the log otherwise
    m_startFailed.store(d_ptr->isRunning() == false, std::memory_order_relaxed);
}

void MasterTimer::stop()
{
    Q_ASSERT(d_ptr != NULL);
    // DMX Total Control: health counters: stopped on purpose, no failure
    m_startFailed.store(false, std::memory_order_relaxed);
    stopAllFunctions();
    d_ptr->stop();

    /* After the timer thread has fully stopped, clear any remaining function
     * pointers to prevent dangling references if a function slipped through
     * the stopAllFunctions/startQueue race window. */
    QMutexLocker locker(&m_functionListMutex);
    m_functionList.clear();
    m_startQueue.clear();
}

void MasterTimer::timerTick(bool wakeUniverses)
{
    Doc *doc = qobject_cast<Doc*> (parent());
    Q_ASSERT(doc != NULL);

#ifdef DEBUG_MASTERTIMER
    qDebug() << "[MasterTimer] *********** tick:" << ticksCount++ << "**********";
#endif

    // DMX Total Control: health counters, the live ticks only
    if (wakeUniverses)
        countLiveTick();

    // DMX Total Control: the beats come from the beat clock (it kept whole ms
    // a beat: 468 ms at 128 BPM, which the FX at that BPM left behind)
    advanceBeatClock(wakeUniverses == false);

    QList<Universe *> universes = doc->inputOutputMap()->claimUniverses();

    timerTickFunctions(universes);
    timerTickDMXSources(universes);

    doc->inputOutputMap()->releaseUniverses();

    m_beatRequested = false;

    // DMX Total Control: the functions of this tick are out of its hands
    m_ticksDone++;

    // DMX Total Control: an offline tick wakes no universe thread. Its caller
    // renders the universes (Universe::renderFrame); a running thread would
    // process the same faders at the same time, in real time, and zero the
    // intensities of its frame while the caller reads them
    if (wakeUniverses == false)
        return;

    //qDebug() << ">>>>>>>> MASTERTIMER TICK";
    emit tickReady();
}

uint MasterTimer::frequency()
{
    return s_frequency;
}

uint MasterTimer::tick()
{
    return s_tick;
}

/*****************************************************************************
 * Functions
 *****************************************************************************/

void MasterTimer::startFunction(Function* function)
{
    if (function == NULL)
        return;

    QMutexLocker locker(&m_functionListMutex);
    if (m_startQueue.contains(function) == false)
        m_startQueue.append(function);
}

void MasterTimer::stopAllFunctions()
{
    // DMX Total Control: what was started since the last tick stops too, or
    // the next tick would start it once this returned (a GO and a stop all
    // in the same frame). While this waits, the tick runs no frame of it:
    // preRun, then postRun with the others. Nothing ticks (the timer is
    // stopped): it never ran, it only leaves the queue
    const bool ticking = d_ptr != NULL && d_ptr->isRunning();
    {
        QMutexLocker locker(&m_functionListMutex);
        for (Function *function : std::as_const(m_startQueue))
            function->stop(FunctionParent::master());
        if (ticking == false)
            m_startQueue.clear();
    }
    // (both under the lock the tick moves the queue into the list with: never
    // the moment in between, when both look empty and this would return
    // while the tick is about to run what it took from the queue)
    auto busy = [this, ticking]() {
        QMutexLocker locker(&m_functionListMutex);
        return m_functionList.isEmpty() == false || (ticking && m_startQueue.isEmpty() == false);
    };

    m_stopAllFunctions = true;

    /* Wait until all functions have been stopped */
    while (busy())
    {
#if defined(WIN32) || defined(Q_OS_WIN)
        Sleep(10);
#else
        usleep(10000);
#endif
    }

    m_stopAllFunctions = false;
}

void MasterTimer::fadeAndStopAll(int timeout)
{
    if (timeout)
    {
        Doc *doc = qobject_cast<Doc*> (parent());
        Q_ASSERT(doc != NULL);

        QList<Universe *> universes = doc->inputOutputMap()->claimUniverses();
        foreach (Universe *universe, universes)
            universe->setFaderFadeOut(timeout);

        doc->inputOutputMap()->releaseUniverses();
    }

    // At last, stop all functions
    stopAllFunctions();
}

bool MasterTimer::isTicking() const
{
    return d_ptr != NULL && d_ptr->isRunning();
}

int MasterTimer::runningFunctions() const
{
    return m_functionList.size();
}

void MasterTimer::setCueSpeed(qreal speed)
{
    // DMX Total Control: the cue speed of every cuelist
    const double bounded = qBound(0.1, double(speed), 10.0);
    if (m_cueSpeed.exchange(bounded) != bounded)
        emit cueSpeedChanged();
}

qreal MasterTimer::cueSpeed() const
{
    return m_cueSpeed.load();
}

/** DMX Total Control: a MIDI timecode older than this has stopped */
static const qint64 kTimecodeStale = 250;

void MasterTimer::setTimecode(qint64 ms, int fps)
{
    // DMX Total Control: (the time first, then when it came)
    m_timecode = ms;
    m_timecodeFps = fps;
    m_timecodeAt = m_timecodeClock.elapsed();
}

qint64 MasterTimer::timecode(int *fps) const
{
    const qint64 at = m_timecodeAt.load();
    if (at < 0 || m_timecodeClock.elapsed() - at > kTimecodeStale)
        return -1;
    if (fps != nullptr)
        *fps = m_timecodeFps.load();
    return m_timecode.load();
}

void MasterTimer::releaseFunction(Function *function)
{
    if (function == NULL)
        return;

    // DMX Total Control: nothing ticks: it only leaves the lists
    if (d_ptr == NULL || d_ptr->isRunning() == false)
    {
        bool wasRunning;
        {
            QMutexLocker locker(&m_functionListMutex);
            m_startQueue.removeAll(function);
            wasRunning = m_functionList.removeAll(function) > 0;
        }
        if (wasRunning)
        {
            Doc *doc = qobject_cast<Doc*> (parent());
            QList<Universe *> universes = doc->inputOutputMap()->claimUniverses();
            function->postRun(this, universes);
            doc->inputOutputMap()->releaseUniverses();
        }
        return;
    }

    auto queued = [this, function]() {
        QMutexLocker locker(&m_functionListMutex);
        return m_startQueue.contains(function);
    };

    QElapsedTimer watchdog;
    watchdog.start();
    while (watchdog.elapsed() < 2000 && d_ptr->isRunning())
    {
        function->stop(FunctionParent::master());
        if (function->isRunning() || queued())
        {
            QThread::msleep(1);
            continue;
        }

        // it may have just stopped (its postRun may not be over yet), or the
        // tick in progress may be about to start it (a show block): once that
        // tick is over the timer holds it no more, unless it queued it again
        const quint64 seen = m_ticksDone;
        while (m_ticksDone == seen && watchdog.elapsed() < 2000 && d_ptr->isRunning())
            QThread::msleep(1);
        if (function->isRunning() == false && queued() == false)
            return;
    }
    if (d_ptr->isRunning())
        qWarning() << Q_FUNC_INFO << "the timer still holds" << function->name();
}

void MasterTimer::timerTickFunctions(QList<Universe *> universes)
{
    // List of m_functionList indices that should be removed at the end of this
    // function. The functions at the indices have been stopped.
    QList<int> removeList;

    bool functionListHasChanged = false;
    bool stoppedAFunction = true;
    bool firstIteration = true;

    while (stoppedAFunction)
    {
        stoppedAFunction = false;
        removeList.clear();

        for (int i = 0; i < m_functionList.size(); i++)
        {
            Function* function = m_functionList.at(i);

            if (function != NULL)
            {
                /* Run the function unless it's supposed to be stopped */
                if (function->stopped() == false && m_stopAllFunctions == false)
                {
                    if (firstIteration)
                    {
                        // DMX Total Control: a new priority, in this thread
                        function->applyPriorityChange();
                        function->write(this, universes);
                    }
                }
                else
                {
                    // Clear function's parentList
                    if (m_stopAllFunctions)
                        function->stop(FunctionParent::master());
                    /* Function should be stopped instead */
                    function->postRun(this, universes);
                    //qDebug() << "[MasterTimer] Add function (ID: " << function->id() << ") to remove list ";
                    removeList << i; // Don't remove the item from the list just yet.
                    functionListHasChanged = true;
                    stoppedAFunction = true;

                    emit functionStopped(function->id());
                }
            }
        }

        // Remove functions that need to be removed AFTER all functions have been run
        // for this round. This is done separately to prevent a case when a function
        // is first removed and then another is added (chaser, for example), keeping the
        // list's size the same, thus preventing the last added function from being run
        // on this round. The indices in removeList are automatically sorted because the
        // list is iterated with an int above from 0 to size, so iterating the removeList
        // backwards here will always remove the correct indices.
        {
            // (DMX Total Control: under the lock a stop all reads the list with)
            QMutexLocker locker(&m_functionListMutex);
            QListIterator <int> it(removeList);
            it.toBack();
            while (it.hasPrevious() == true)
                m_functionList.removeAt(it.previous());
        }

        firstIteration = false;
    }

    {
        QMutexLocker locker(&m_functionListMutex);
        while (m_startQueue.size() > 0)
        {
            QList<Function*> startQueue(m_startQueue);
            m_startQueue.clear();
            // DMX Total Control: into the list before the lock goes (a stop
            // all reads both under it); the ones already in it start again
            QList<Function*> restarted;
            for (Function *f : std::as_const(startQueue))
            {
                if (m_functionList.contains(f))
                {
                    restarted.append(f);
                }
                else
                {
                    m_functionList.append(f);
                    functionListHasChanged = true;
                }
            }
            locker.unlock();

            foreach (Function* f, startQueue)
            {
                if (restarted.contains(f))
                    f->postRun(this, universes);
                f->elapsedFromStart();
                f->preRun(this);
                // DMX Total Control: a stop all waits for it, and one stopped
                // before its first frame (a GO and a stop in the same frame):
                // no frame, it stops with the next tick (a frame would start
                // the first step of a chaser, after the stop)
                if (m_stopAllFunctions == false && f->stopped() == false)
                    f->write(this, universes);
                emit functionStarted(f->id());
            }

            locker.relock();
        }
    }

    if (functionListHasChanged)
        emit functionListChanged();
}

/****************************************************************************
 * DMX Sources
 ****************************************************************************/

void MasterTimer::registerDMXSource(DMXSource *source)
{
    Q_ASSERT(source != NULL);

    QMutexLocker lock(&m_dmxSourceListMutex);
    if (m_dmxSourceList.contains(source) == false)
        m_dmxSourceList.append(source);
}

void MasterTimer::unregisterDMXSource(DMXSource *source)
{
    Q_ASSERT(source != NULL);

    QMutexLocker lock(&m_dmxSourceListMutex);
    m_dmxSourceList.removeAll(source);
}

void MasterTimer::timerTickDMXSources(QList<Universe *> universes)
{
    /* Lock before accessing the DMX sources list. */
    QMutexLocker lock(&m_dmxSourceListMutex);

    foreach (DMXSource *source, m_dmxSourceList)
    {
        Q_ASSERT(source != NULL);

#ifdef DEBUG_MASTERTIMER
        qDebug() << "[MasterTimer] ticking DMX source" << i;
#endif

        /* Get DMX data from the source */
        source->writeDMX(this, universes);
    }
}

/*************************************************************************
 * Beats generation
 *************************************************************************/

void MasterTimer::setBeatSourceType(MasterTimer::BeatsSourceType type)
{
    if (type == m_beatSourceType)
        return;

    // DMX Total Control: the beat clock goes on (the beats of an external
    // source count from where it is)
    m_externalBeats.store(0);

    m_beatSourceType = type;
}

MasterTimer::BeatsSourceType MasterTimer::beatSourceType() const
{
    return m_beatSourceType;
}

void MasterTimer::requestBpmNumber(int bpm)
{
    if (bpm == m_currentBPM && qFuzzyCompare(m_bpm.load(), double(bpm)))
        return;

    // DMX Total Control: the exact BPM is that whole number
    requestBpm(bpm);
}

int MasterTimer::bpmNumber() const
{
    return m_currentBPM;
}

int MasterTimer::beatTimeDuration() const
{
    return m_beatTimeDuration;
}

int MasterTimer::timeToNextBeat() const
{
    // DMX Total Control: from the beat clock
    const double beats = m_beats.load();
    return int(std::round((std::floor(beats) + 1.0 - beats) * beatDuration()));
}

int MasterTimer::nextBeatTimeOffset() const
{
    // get the time offset to the next beat
    int toNext = timeToNextBeat();
    // get the percentage of beat time passed
    int beatPercentage = (100 * toNext) / m_beatTimeDuration;

    // if a Function has been started within the first LATE_TO_BEAT_THRESHOLD %
    // of a beat, then it means it is "late" but there's
    // no need to wait a whole beat
    if (beatPercentage <= LATE_TO_BEAT_THRESHOLD)
        return toNext;

    // otherwise we're running early, so we should wait the
    // whole remaining time
    return -toNext;
}

bool MasterTimer::isBeat() const
{
    return m_beatRequested;
}

void MasterTimer::requestBeat()
{
    // forceful request of a beat, processed at
    // the next timerTick call. DMX Total Control: counted, so that one asked
    // for while a tick runs is not lost (the tick clears m_beatRequested)
    m_externalBeats.fetch_add(1);
}

/*****************************************************************************
 * The beat clock (DMX Total Control)
 *****************************************************************************/

void MasterTimer::requestBpm(qreal bpm)
{
    // (no tempo is no clock: it stays where it was)
    if (bpm <= 0 || qFuzzyCompare(m_bpm.load(), double(bpm)))
        return;

    m_bpm.store(bpm);
    m_currentBPM = qMax(1, qRound(bpm));
    m_beatTimeDuration = qMax(1, qRound(60000.0 / bpm));

    emit bpmNumberChanged(m_currentBPM);
}

qreal MasterTimer::bpm() const
{
    return m_bpm.load();
}

qreal MasterTimer::beatDuration() const
{
    return 60000.0 / qMax(0.001, m_bpm.load());
}

qreal MasterTimer::beatPosition() const
{
    return m_beats.load();
}

void MasterTimer::anchorBeat(bool one, double phase)
{
    // (before the time, that the tick takes first)
    if (one)
        m_anchorOne.store(true);
    m_anchorPhase.store(phase);
    m_anchorAt.store(m_beatClock.nsecsElapsed());
}

qreal MasterTimer::beatOrigin() const
{
    return m_beatOrigin.load();
}

int MasterTimer::beatAnchors() const
{
    return m_anchors.load();
}

/** (a whole number a little below it counts as it: sums of fractions) */
static double wholeBeats(double beats)
{
    return std::floor(beats + 1e-7);
}

void MasterTimer::advanceBeatClock(bool offline)
{
    // the time since the last tick: real ms in the timer thread (a tick that
    // came late goes as far), a tick offline
    const qint64 now = m_beatClock.nsecsElapsed();
    double ms = double(s_tick);
    if (offline == false)
        ms = m_beatTickAt < 0 ? 0.0 : double(now - m_beatTickAt) / 1e6;
    m_beatTickAt = offline ? -1 : now;

    const double bpm = m_bpm.load();
    const double before = m_beats.load();
    const double step = ms * bpm / 60000.0;
    double beats = before + step;

    // a beat now (the show TAP): the clock at that time goes to its nearest
    // whole beat, and on from there
    const qint64 at = m_anchorAt.exchange(-1);
    if (at >= 0)
    {
        const double late = offline ? 0.0 : qBound(0.0, double(now - at) / 1e6 * bpm / 60000.0, step);
        const double phase = m_anchorPhase.load();
        const double beat = std::round(beats - late - phase) + phase;
        beats = beat + late;
        if (m_anchorOne.exchange(false))
            m_beatOrigin.store(beat);
        m_anchors.fetch_add(1);
    }

    const bool requested = m_externalBeats.exchange(0) > 0;
    if (requested)
        m_beatRequested = true;
    switch (m_beatSourceType)
    {
        case Internal:
            // a beat at each whole number it passes
            if (wholeBeats(beats) > wholeBeats(before))
            {
                m_beatRequested = true;
                emit beat();
            }
        break;
        case External:
            // the beats of the source are the whole numbers: on one, the
            // clock goes to the nearest one. In between it runs at the BPM,
            // also when none comes (a break with no kick, a MIDI clock that
            // stopped: what goes on the beat stood still)
            if (requested)
                beats = std::round(beats);
        break;
        case None:
        default:
            m_beatRequested = false;
        break;
    }
    m_beats.store(beats);
}

/*****************************************************************************
 * Offline rendering (DMX Total Control)
 *****************************************************************************/

void MasterTimer::renderTick()
{
    timerTick(false);
}

/*****************************************************************************
 * DMX Total Control: health counters
 *****************************************************************************/

quint64 MasterTimer::missedPeriods(qint64 gapNs, qint64 periodNs)
{
    // (two periods, not one and a half: the timer queue fires on the 15.6 ms
    // clock of the system, a 20 ms tick comes after 15.6 or 31.2 ms)
    if (periodNs <= 0 || gapNs < 2 * periodNs)
        return 0;
    return quint64(gapNs / periodNs - 1);
}

void MasterTimer::countLiveTick()
{
    const qint64 now = m_healthClock.nsecsElapsed();
    const qint64 last = m_lastTickNs.exchange(now, std::memory_order_relaxed);
    if (last < 0)
        return;
    const qint64 gap = now - last;
    const quint64 missed = missedPeriods(gap, qint64(s_tick) * 1000000);
    if (missed > 0)
        m_lateTicks.fetch_add(missed, std::memory_order_relaxed);
    qint64 longest = m_longestGapNs.load(std::memory_order_relaxed);
    while (gap > longest &&
           m_longestGapNs.compare_exchange_weak(longest, gap, std::memory_order_relaxed) == false)
    {
    }
}

quint64 MasterTimer::lateTicks() const
{
    return m_lateTicks.load(std::memory_order_relaxed);
}

qint64 MasterTimer::takeLongestGapMs()
{
    return m_longestGapNs.exchange(0, std::memory_order_relaxed) / 1000000;
}

quint64 MasterTimer::ticksDone() const
{
    return m_ticksDone.load(std::memory_order_relaxed);
}

qint64 MasterTimer::msSinceLastTick() const
{
    const qint64 last = m_lastTickNs.load(std::memory_order_relaxed);
    if (last < 0)
        return -1;
    return qMax(qint64(0), m_healthClock.nsecsElapsed() - last) / 1000000;
}

quint64 MasterTimer::startCount() const
{
    return m_starts.load(std::memory_order_relaxed);
}

bool MasterTimer::startFailed() const
{
    return m_startFailed.load(std::memory_order_relaxed);
}
