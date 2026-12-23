/*
  DMX Total Control
  scenetaps.cpp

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
#include <QHash>
#include <QList>
#include <algorithm>
#include <cmath>

#include "scenetaps.h"
#include "function.h"
#include "fxscene.h"

namespace
{

/** The presses of a scene: the last one, and the spacing of the last beats */
struct Presses
{
    qint64 last = -1;
    TapRow row;
};

QHash<quint32, Presses> &presses()
{
    static QHash<quint32, Presses> map;
    return map;
}

SceneTaps::Mode s_mode = SceneTaps::Toggle;
quint32 s_focus = Function::invalidId();

qint64 clockMs()
{
    static QElapsedTimer clock;
    if (clock.isValid() == false)
        clock.start();
    return clock.elapsed();
}

/** A press of a running scene with steps: a beat when it comes in a row (a
 *  step now, and its rhythm from the second beat on; an FX scene: its FX at
 *  the BPM of the show go to the next beat, a cycle at x1 further). @return
 *  whether it was one; $always: a step now anyway (Go: each press is a step;
 *  the first of a row, an FX scene: those FX start their cycle again) */
bool beat(Function *f, qint64 now, bool always)
{
    Presses &p = presses()[f->id()];
    const qint64 since = p.last >= 0 ? now - p.last : -1;
    // (a double click, a bouncing pad: one press, at the time of the first)
    if (since >= 0 && since < 100)
        return always;
    p.last = now;
    const bool inRow = since >= 100 && since <= SceneTaps::window();
    if (inRow == false)
        p.row.clear();
    if (inRow == false && always == false)
        return false;

    // its step now (not while paused: it would come on resuming): the first
    // of a row, or the next beat of the row...
    if (f->isPaused() == false)
        f->tapBeat(inRow);
    if (inRow == false)
        return true;
    // ...and the rhythm, the spacing of the last beats, in its own time:
    // with a live speed it plays what was tapped. A press far off it (on
    // the next bar, to put it in time) keeps it
    const qreal period = p.row.add(qreal(since));
    if (period > 0)
        f->setTapPeriodMs(period * qMax(0.01, f->speedFactor()));
    return true;
}

/** A press that starts it (or stops it): the count starts again */
void restart(Function *f, qint64 now)
{
    Presses &p = presses()[f->id()];
    p.last = now;
    p.row.clear();
}

/** The ms a beat of $presses (TapRow), 0 with less than two: the median of
 *  what each two of them say, which one that came late doesn't move */
qreal spacingOf(const QList<QPointF> &presses)
{
    QList<qreal> each;
    for (int a = 0; a < presses.count(); a++)
        for (int b = a + 1; b < presses.count(); b++)
            each.append((presses.at(b).y() - presses.at(a).y()) / (presses.at(b).x() - presses.at(a).x()));
    if (each.isEmpty())
        return 0;
    std::sort(each.begin(), each.end());
    const int half = int(each.count()) / 2;
    return each.count() % 2 == 1 ? each.at(half) : (each.at(half - 1) + each.at(half)) / 2.0;
}

} // namespace

qreal TapRow::add(qreal since)
{
    if (m_presses.isEmpty())
        m_presses.append(QPointF(0, 0));
    m_last += since;
    // the beat it is, from the last one that timed
    const qreal spacing = period();
    const qreal gone = spacing > 0 ? (m_last - m_presses.last().y()) / spacing : 1.0;
    const qreal beats = qMax(1.0, std::round(gone));
    if (spacing > 0 && (since < 0.6 * spacing || since > 1.6 * spacing || qAbs(gone - beats) > 0.3))
    {
        // off its beat or the spacing: a beat that times nothing, unless the
        // one before was off the same way (a new tempo)
        if (m_odd > 0 && qAbs(since - m_odd) <= 0.15 * m_odd)
        {
            m_presses = { QPointF(0, m_last - since - m_odd), QPointF(1, m_last - since), QPointF(2, m_last) };
            m_odd = 0;
            return period();
        }
        m_odd = since;
        return 0;
    }
    m_odd = 0;
    m_presses.append(QPointF(m_presses.last().x() + beats, m_last));
    if (m_presses.count() > 17)
        m_presses.removeFirst();
    // the last ones go at another tempo: it is theirs
    const QList<QPointF> recent = m_presses.mid(qMax(0, int(m_presses.count()) - 5));
    if (qAbs(spacingOf(recent) / period() - 1.0) > 0.05)
        m_presses = recent;
    return period();
}

qreal TapRow::period() const
{
    return spacingOf(m_presses);
}

void TapRow::clear()
{
    m_presses.clear();
    m_last = 0;
    m_odd = 0;
}

void SceneTaps::setMode(Mode mode)
{
    s_mode = mode;
}

SceneTaps::Mode SceneTaps::mode()
{
    return s_mode;
}

bool SceneTaps::tappable(const Function *f)
{
    if (f == nullptr)
        return false;
    // an FX scene with FX at the BPM of the show: a beat starts their cycle
    // again, and the rhythm is theirs instead of that BPM
    if (const FXScene *fx = qobject_cast<const FXScene *>(f))
        return fx->hasSyncedLayer();
    return f->type() == Function::ChaserType || f->type() == Function::SequenceType ||
           f->type() == Function::CuelistType;
}

quint32 SceneTaps::focus()
{
    return s_focus;
}

SceneTaps::Outcome SceneTaps::press(Function *f, bool active, qint64 now)
{
    if (f == nullptr)
        return Keep;
    if (now < 0)
        now = clockMs();
    const bool steps = tappable(f);
    if (steps)
        s_focus = f->id();

    switch (s_mode)
    {
        case Stop:
            if (steps)
                restart(f, now);
            return active ? StopIt : Keep;
        case Go:
            if (active == false)
            {
                if (steps)
                    restart(f, now);
                return StartIt;
            }
            // running: each press a step, in a row its rhythm
            if (steps)
                beat(f, now, true);
            return Keep;
        case Toggle:
        default:
            if (steps == false)
                return ToggleIt;
            if (active == false)
            {
                restart(f, now);
                return ToggleIt;
            }
            // presses in a row of a running one are beats; one after a pause stops it
            return beat(f, now, false) ? Keep : ToggleIt;
    }
}

void SceneTaps::clear()
{
    presses().clear();
    s_focus = Function::invalidId();
}
