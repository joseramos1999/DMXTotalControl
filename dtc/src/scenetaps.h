/*
  DMX Total Control
  scenetaps.h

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

#ifndef SCENETAPS_H
#define SCENETAPS_H

#include <QtGlobal>
#include <QList>
#include <QPointF>

class Function;

/**
 * The spacing of a row of taps (of a scene's button or of the show TAP), with
 * the fractions of a ms: the one its last 17 presses fit best, so one that
 * comes a little early or late hardly moves it. A press far off its beat (the
 * program was busy) or off that spacing (on a later beat, to put the light
 * back in time, or after a missed one) is a beat that times nothing: the tempo
 * stays. Two such presses in a row that agree are a new tempo; so is what the
 * last five fit, when it is no longer that of the row.
 */
class TapRow
{
public:
    /** A press of the row $since ms after the last one. @return the new
     *  spacing (ms), or 0 when it stays as it was */
    qreal add(qreal since);
    /** The spacing so far (ms), 0: none yet */
    qreal period() const;
    void clear();

private:
    /** The presses that time: the beat of the row (x) and its ms (y) */
    QList<QPointF> m_presses;
    /** the last press (ms of the row), and how long after the one before when
     *  it was off its beat, 0: it wasn't */
    qreal m_last = 0;
    qreal m_odd = 0;
};

/**
 * What a press of a scene's own button does (a tile of Live, a button of
 * the SHOW, a mapping, the phone), and the rhythm of a scene with steps or
 * of a cuelist, tapped on that button.
 *
 * The buttons work in one of three modes:
 * - Go: a press starts it, and the presses of a running one are beats; it
 *   never stops it;
 * - Stop: a press stops it;
 * - Toggle: a press starts it or stops it; presses of a running scene with
 *   steps less than window() apart are beats instead (no stop).
 * The program works in Go or Stop, the GO and Stop of its top bar (always
 * one of them, Go when it starts: DtcCore); Toggle is the mode of groups
 * with no program around them (Zone::trigger starts or stops a scene).
 * A beat plays its step (a cue) now; from two beats in a row it plays a
 * step a beat, the spacing of the last ones (Function::setTapPeriod, saved
 * with it); a beat of a row less than half a beat after a step of that
 * rhythm is that step, tapped late (Function::tapBeat); a press far off the
 * rhythm (TapRow) keeps it. An FX scene with
 * FX at the BPM of the show takes a rhythm too: the first beat of a row
 * starts the cycle of those FX again, each next one puts them a cycle (at
 * x1) further (a chase on its next set), and from two in a row they do a
 * cycle a beat instead of following that BPM. Only presses of a running
 * scene are beats: the one that starts it starts the count.
 */
class SceneTaps
{
public:
    enum Mode { Toggle, Go, Stop };
    static void setMode(Mode mode);
    static Mode mode();

    /** What the caller does with the press */
    enum Outcome
    {
        ToggleIt,   ///< Toggle: start it, or stop it
        StartIt,    ///< start it (it doesn't play)
        StopIt,     ///< stop it (it plays)
        Keep        ///< nothing: a beat, or nothing to do in this mode
    };

    /** A press of $f's own button, running ($active) or not, at $now (ms, -1:
     *  the clock) */
    static Outcome press(Function *f, bool active, qint64 now = -1);

    /** Whether $f takes a rhythm: steps, cuelists, and FX scenes with an FX
     *  at the BPM of the show (FXScene::hasSyncedLayer) */
    static bool tappable(const Function *f);

    /** The scene with steps whose button was pressed last (the rhythm bar
     *  follows it while it plays); an invalid ID if none */
    static quint32 focus();

    /** Presses further apart are not beats (ms) */
    static int window() { return 2000; }

    /** Forget the presses (a new show) */
    static void clear();
};

#endif
