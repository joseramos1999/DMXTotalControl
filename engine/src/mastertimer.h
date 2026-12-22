/*
  Q Light Controller Plus
  mastertimer.h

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

#ifndef MASTERTIMER_H
#define MASTERTIMER_H

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QMutex>
#include <QList>
#include <atomic>

class MasterTimerPrivate;
class GenericFader;
class FadeChannel;
class DMXSource;
class Function;
class Universe;
class Doc;

/** @addtogroup engine Engine
 * @{
 */

class MasterTimer : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY(MasterTimer)

    friend class MasterTimerPrivate;

    /*************************************************************************
     * Initialization
     *************************************************************************/
public:
    /**
     * Create a new MasterTimer instance. MasterTimer takes care of running
     * functions and driving internal DMX universe dumping to output plugins.
     *
     * @param parent The parent Doc that owns the instance
     */
    MasterTimer(Doc* doc);

    /** Destroy a MasterTimer instance */
    virtual ~MasterTimer();

    /** Start the MasterTimer */
    void start();

    /** Stop the MasterTimer */
    void stop();

    /** Get the timer tick frequency in Hertz */
    static uint frequency();

    /** Get the length of one timer tick in milliseconds */
    static uint tick();

    /** DMX Total Control: run one tick now, without the timer thread
     *  (offline rendering, e.g. turning effects into steps). The universe
     *  threads get no frame from it: the caller renders the universes
     *  (Universe::renderFrame) */
    void renderTick();

signals:
    void tickReady();

private:
    /** Execute one timer tick (called by MasterTimerPrivate). DMX Total
     *  Control: $wakeUniverses false (an offline tick) emits no tickReady */
    void timerTick(bool wakeUniverses = true);

private:
    /** The timer tick frequency in Hertz */
    static uint s_frequency;

    /** Duration in milliseconds of a single tick */
    static uint s_tick;

    /** The private reference to a MasterTimer platform dependent implementation */
    MasterTimerPrivate* d_ptr;

    /*********************************************************************
     * Functions
     *********************************************************************/
public:
    /** Start the given function */
    /** This should be called by the function itself */
    virtual void startFunction(Function* function);

    /** Stop all functions. Doesn't affect registered DMX sources. */
    void stopAllFunctions();

    /** Fade all functions for a given time and then stop them all */
    void fadeAndStopAll(int timeout);

    /** Get the number of currently running functions */
    int runningFunctions() const;

    /** DMX Total Control: the timer ticks (started, not stopped) */
    bool isTicking() const;

    /** DMX Total Control: a cuelist tells it went to a cue (from its write
     *  method, in the timer thread): emits cueStarted */
    void notifyCueStarted(quint32 functionId, quint32 cueUid) { emit cueStarted(functionId, cueUid); }
    /** DMX Total Control: the same for a cue with actions, started by a GO,
     *  a Follow, a Wait or a jump: emits cueActions */
    void notifyCueActions(quint32 functionId, quint32 cueUid) { emit cueActions(functionId, cueUid); }

    /** DMX Total Control: the speed of every cuelist (its fades, delays,
     *  Follow and Wait), on top of its own live speed: 2 plays them twice as
     *  fast. 0.1 - 10, 1 by default; not saved. Any thread; the cuelists
     *  read it on each frame, also for the fades that run */
    void setCueSpeed(qreal speed);
    qreal cueSpeed() const;

    /** DMX Total Control: the time of a MIDI timecode that came in (ms from
     *  00:00:00:00) and its frame rate (24, 25, 29: 29.97 drop-frame, 30).
     *  Any thread; the Timecode cuelists that follow it read it each frame */
    void setTimecode(qint64 ms, int fps);
    /** The last time setTimecode got, and its frame rate in $fps; -1 when
     *  none came in the last 250 ms (a source that stopped, or none) */
    qint64 timecode(int *fps = nullptr) const;

    /** DMX Total Control: call it before $function is deleted (and after it
     *  left the Doc). It stops, and this returns once the timer thread holds
     *  it no more: not running, not waiting to start, and the tick that might
     *  have had it in hand (a show starting a block) is over. Without the
     *  timer thread, it only leaves the lists of the timer */
    void releaseFunction(Function *function);

signals:
    /** Tells that the list of running functions has changed */
    void functionListChanged();

    /** Emitted when a Function is started */
    void functionStarted(quint32 id);

    /** Emitted when a Function has just been stopped */
    void functionStopped(quint32 id);

    /** DMX Total Control: a cuelist went to a cue (GO, BACK, jump, follow).
     *  Emitted in the timer thread (receivers in the GUI thread get it queued) */
    void cueStarted(quint32 functionId, quint32 cueUid);
    /** DMX Total Control: a cue with actions started (not by a BACK, nor a
     *  super-scene seek): the app does them. Emitted in the timer thread */
    void cueActions(quint32 functionId, quint32 cueUid);
    /** DMX Total Control: setCueSpeed changed it (in the thread that called it) */
    void cueSpeedChanged();

private:
    /** Execute one timer tick for each registered Function */
    void timerTickFunctions(QList<Universe *> universes);

private:
    /** List of currently running functions */
    QList <Function*> m_functionList;
    QList <Function*> m_startQueue;

    /** Mutex that guards access to m_startQueue */
    QMutex m_functionListMutex;

    /** Flag for stopping all functions */
    std::atomic<bool> m_stopAllFunctions;

    /** DMX Total Control: the ticks done (see releaseFunction) */
    std::atomic<quint64> m_ticksDone;

    /** DMX Total Control: see setCueSpeed */
    std::atomic<double> m_cueSpeed;

    /** DMX Total Control: see setTimecode; when it came in (m_timecodeClock
     *  ms, -1: never) */
    std::atomic<qint64> m_timecode;
    std::atomic<int> m_timecodeFps;
    std::atomic<qint64> m_timecodeAt;
    QElapsedTimer m_timecodeClock;

    /*********************************************************************
     * DMX Total Control: health counters. Read by the health pilot in the
     * GUI thread; written by the timer thread in its live ticks only (an
     * offline tick, renderTick, never counts). Relaxed atomics, no lock
     *********************************************************************/
public:
    /** The tick periods of $periodNs a gap of $gapNs between two ticks
     *  missed: gapNs / periodNs - 1 from two periods on, else 0 (the timer
     *  queue fires on the 15.6 ms clock: a 20 ms tick normally comes after
     *  15.6 or 31.2 ms, which never counts) */
    static quint64 missedPeriods(qint64 gapNs, qint64 periodNs);
    /** The periods missed by the live ticks since the timer was made */
    quint64 lateTicks() const;
    /** The longest gap between two live ticks since the last call, ms (it
     *  starts again from 0) */
    qint64 takeLongestGapMs();
    /** The ticks done, live and offline (the counter of releaseFunction) */
    quint64 ticksDone() const;
    /** How long ago the last live tick began, ms; -1: none since start() */
    qint64 msSinceLastTick() const;
    /** How many times start() was called (the pilot gives each start 3 s) */
    quint64 startCount() const;
    /** The last start() didn't make it tick (the system timer refused);
     *  stop() and a start that ticks clear it. A stop never sets it: a
     *  timer stopped on purpose is no failure */
    bool startFailed() const;

private:
    /** A live tick begins (the timer thread; timer-queue callbacks may
     *  overlap: only atomics) */
    void countLiveTick();

    QElapsedTimer m_healthClock;
    std::atomic<quint64> m_lateTicks { 0 };
    std::atomic<qint64> m_longestGapNs { 0 };
    /** When the last live tick began (ns of m_healthClock); -1: none since start() */
    std::atomic<qint64> m_lastTickNs { -1 };
    std::atomic<quint64> m_starts { 0 };
    /** (start() and stop() only, the GUI thread) */
    std::atomic<bool> m_startFailed { false };

    /*************************************************************************
     * DMX Sources
     *************************************************************************/
public:
    /**
     * Register a DMXSource for additional DMX data output (sliders and
     * other directly user-controlled gadgets). Each DMXSource instance
     * can be registered exactly once.
     *
     * @param source The DMXSource to register
     */
    virtual void registerDMXSource(DMXSource *source);

    /**
     * Unregister a previously registered DMXSource. This should be called
     * in the DMXSource's destructor (at the latest).
     *
     * @param source The DMXSource to unregister
     */
    virtual void unregisterDMXSource(DMXSource *source);

private:
    /** Execute one timer tick for each registered DMXSource */
    void timerTickDMXSources(QList<Universe *> universes);

private:
    /** List of currently registered DMX sources */
    QList <DMXSource*> m_dmxSourceList;

    /** Mutex that guards access to m_dmxSourceList
     *
     * In case both m_functionListMutex and m_dmxSourceListMutex are needed,
     * always lock m_functionListMutex first!
     */
#if QT_VERSION < QT_VERSION_CHECK(5, 14, 0)
    QMutex m_dmxSourceListMutex;
#else
    QRecursiveMutex m_dmxSourceListMutex;
#endif

    /*************************************************************************
     * Beats generation
     *************************************************************************/
public:
    enum BeatsSourceType
    {
        None,       //! MasterTimer won't bother to perform any beat generation
        Internal,   //! MasterTimer will be the beat generator
        External    //! Beats requests will come from an external source,
                    //! like MIDI beat clock or AudioInput BPM detection
    };

    /** Set the type of source for beats generation. */
    void setBeatSourceType(BeatsSourceType type);

    /** Get the current type of beat generation source */
    BeatsSourceType beatSourceType() const;

    /** Requests a $bpm number to be generated by MasterTimer if m_beatSourceType is "Internal",
     *  otherwise informs MasterTimer about how many $bpm have been detected by an external generator */
    void requestBpmNumber(int bpm);

    /** Get the current number of BPM under MasterTimer control */
    int bpmNumber() const;

    /** Get the duration of a beat in milliseconds */
    int beatTimeDuration() const;

    /** Get the time in milliseconds to the next beat */
    int timeToNextBeat() const;

    /** Get a positive or negative time offset in milliseconds that
     *  indicates how close the current timer tick is from a beat.
     *
     *  Example: a Scene with 1 beat fade in, at 120BPM (= 500ms)
     *  If the Scene is started 60ms after a beat, then this method returns 60,
     *  so the fade in should be 440ms long.
     *  If the Scene is started 380ms after a beat, then this method returns -120,
     *  so the fade in should be 620ms long.
     */
    int nextBeatTimeOffset() const;

    /** Return true if the current tick is also a beat, otherwise false */
    bool isBeat() const;

    /** Request MasterTimer to generate a beat. This is typically used by
     *  external beat detectors/generators. Note that this is a request, and
     *  not an immediate beat generation, since MasterTimer still works with ticks
     *  so the requested beat will happen in the worst case after a s_tick time, so typically 20ms
     *  unless otherwise specified by MASTERTIMER_FREQUENCY.
     *  This is quite safe cause even 300bpm should happen every 200ms. */
    void requestBeat();

    /** DMX Total Control: the exact BPM, with its fractions (a tapped tempo):
     *  requestBpmNumber() and bpmNumber() are its whole number */
    void requestBpm(qreal bpm);
    qreal bpm() const;
    /** DMX Total Control: the exact length of a beat, in ms */
    qreal beatDuration() const;

    /** DMX Total Control: the beat clock, in beats (with their fractions)
     *  since the timer was made, at the exact BPM. Each tick moves it on, by
     *  the real time in the timer thread and by a tick offline (renderTick);
     *  a beat (isBeat, beat()) is each whole number it passes. A new BPM goes
     *  on from where it is. The chasers in beats, the Chase cuelists, the FX
     *  at the BPM of the show and the beat signal all go on it. Any thread */
    qreal beatPosition() const;
    /** DMX Total Control: a beat now (the show TAP): at the next tick the
     *  clock goes to the whole beat nearest to the time of the call (a beat
     *  when that is ahead). $one («On the 1»): that beat is the first of the
     *  music from now on (beatOrigin). $phase: not on the beat but that far
     *  in it (0.5: between two). Any thread */
    void anchorBeat(bool one = false, double phase = 0.0);
    /** DMX Total Control: the whole beat the FX at the BPM of the show count
     *  from (anchorBeat). The clock itself never goes back to 0: the chasers
     *  and the Chase cuelists keep their ends on it */
    qreal beatOrigin() const;
    /** DMX Total Control: how many times a beat moved the clock (anchorBeat):
     *  what goes on it goes back on its beats */
    int beatAnchors() const;

signals:
    void bpmNumberChanged(int bpm);
    void beat();

private:
    /** DMX Total Control: moves the beat clock on at a tick */
    void advanceBeatClock(bool offline);

    /** The current type of beat source */
    BeatsSourceType m_beatSourceType;
    /** The current number of beats per minute emitted by a generator */
    int m_currentBPM;
    /** The duration of a beat in milliseconds according to m_currentBPM */
    int m_beatTimeDuration;
    /** Flag to request a beat generation at the next MasterTimer tick */
    bool m_beatRequested;
    /** DMX Total Control: the exact BPM, the beat clock (beatPosition), the
     *  beats of an external source not taken yet (requestBeat), the time of
     *  the last tick and of a beat to come (ns of m_beatClock; -1: none) and
     *  the beats taken */
    std::atomic<double> m_bpm;
    std::atomic<double> m_beats;
    std::atomic<int> m_externalBeats;
    QElapsedTimer m_beatClock;
    qint64 m_beatTickAt;
    std::atomic<qint64> m_anchorAt;
    std::atomic<int> m_anchors;
    std::atomic<bool> m_anchorOne;
    std::atomic<double> m_anchorPhase;
    std::atomic<double> m_beatOrigin;
};

/** @} */

#endif
