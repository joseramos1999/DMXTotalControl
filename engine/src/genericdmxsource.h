/*
  Q Light Controller
  genericdmxsource.h

  Copyright (C) Heikki Junnila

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

#ifndef GENERICDMXSOURCE_H
#define GENERICDMXSOURCE_H

#include <QMutex>
#include <QSet>
#include <QPair>
#include <QMap>

#include "scenevalue.h"
#include "dmxsource.h"

class Doc;
class GenericFader;

/** @addtogroup engine Engine
 * @{
 */

/**
 * This is a generic DMX source, that registers itself to doc->masterTimer() when
 * started and unregisters when deleted. Values set with set() are written to
 * UniverseArray on each writeDMX() call (called by MasterTimer); HTP values continuously
 * and LTP values only once (after which they will be removed from m_values).
 */
class GenericDMXSource final : public DMXSource
{
public:
    GenericDMXSource(Doc* doc);
    ~GenericDMXSource();

    /** Set the value of a fixture channel. DMX Total Control: in $fadeMs,
     *  from what goes out now; 0 is at once, also over a fade */
    void set(quint32 fxi, quint32 ch, uchar value, uint fadeMs = 0);

    /** Unset the value of a fixture channel. DMX Total Control: in $fadeMs it
     *  goes to what the faders below send; 0 is at once */
    void unset(quint32 fxi, quint32 ch, uint fadeMs = 0);

    /** Unset all the previously set channels/values */
    void unsetAll();

    /** DMX Total Control: does something unset still leave in its time? */
    bool isLeaving();

    /** Enable/disable output */
    void setOutputEnabled(bool enable);

    /** Check, whether output is enabled */
    bool isOutputEnabled() const;

    /** Returns how many channels this source is handling */
    quint32 channelsCount() const;

    /** Return the currently set values as a list of SceneValue */
    QList<SceneValue> channels();

    /** DMX Total Control: the priority of these values against the scenes (0-10):
     *  they beat the scenes of this priority and below. -1 beats everything */
    void setPriority(int priority);
    int priority() const;

    /** DMX Total Control: «Fijar»: the fixtures whose pan and tilt these
     *  values hold still (GenericFader::setHeldFixtures) */
    void setHeldFixtures(const QSet<quint32> &fixtures);

    /** @reimp */
    void writeDMX(MasterTimer* timer, QList<Universe*> ua) override;

private:
    /** DMX Total Control: a value on its way. Both bytes of a pair go as one:
     *  each one keeps the whole ($from, $to) and sends its part ($shift) */
    struct Fade
    {
        uint ms = 0;
        uint elapsed = 0;
        bool started = false;
        bool paired = false;
        qint32 from = 0;
        qint32 to = 0;
        int shift = 0;
    };

    /** The fades just asked for start from what $ua send now */
    void startFades(const QList<Universe*> &ua);
    /** The values unset since the last tick leave the faders: at once, or in
     *  a fader of their own that takes them to what's below */
    void removeUnset(const QList<Universe*> &ua);
    QSharedPointer<GenericFader> newFader(Universe *universe) const;

    Doc *m_doc;
    int m_priority;
    bool m_priorityChanged;
    QMutex m_mutex;
    QSet<quint32> m_held;   // DMX Total Control
    QMap <QPair<quint32,quint32>,uchar> m_values;
    /** Channels unset since the last writeDMX, to drop from the faders, and
     *  the time (ms) they take */
    QMap <QPair<quint32,quint32>,uint> m_removed;
    /** DMX Total Control: the values on their way */
    QMap <QPair<quint32,quint32>,Fade> m_fades;
    /** DMX Total Control: the faders of what is leaving (each one ends itself) */
    QList <QSharedPointer<GenericFader>> m_leaving;
    bool m_outputEnabled;
    bool m_clearRequest;
    bool m_changed;
    /** Map used to lookup a GenericFader instance for a Universe ID */
    QMap<quint32, QSharedPointer<GenericFader> > m_fadersMap;
};

/** @} */

#endif
