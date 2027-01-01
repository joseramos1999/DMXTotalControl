/*
  Q Light Controller
  genericdmxsource.cpp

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

#include "genericdmxsource.h"
#include "genericfader.h"
#include "mastertimer.h"
#include "fadechannel.h"
#include "qlcfixturemode.h"
#include "universe.h"
#include "doc.h"

#include <cmath>

GenericDMXSource::GenericDMXSource(Doc* doc)
    : m_doc(doc)
    , m_priority(-1)
    , m_priorityChanged(false)
    , m_outputEnabled(false)
    , m_clearRequest(false)
    , m_changed(false)
{
    Q_ASSERT(m_doc != NULL);
    m_doc->masterTimer()->registerDMXSource(this);
}

GenericDMXSource::~GenericDMXSource()
{
    foreach (QSharedPointer<GenericFader> fader, m_fadersMap)
    {
        if (!fader.isNull())
            fader->requestDelete();
    }
    m_fadersMap.clear();
    for (const QSharedPointer<GenericFader> &fader : std::as_const(m_leaving))
        fader->requestDelete();
    m_leaving.clear();

    m_doc->masterTimer()->unregisterDMXSource(this);
}

/** DMX Total Control: NoGroup without the channel */
static QLCChannel::Group groupOf(const Fixture *fixture, quint32 channel)
{
    const QLCChannel *ch = fixture != nullptr ? fixture->channel(channel) : nullptr;
    return ch != nullptr ? ch->group() : QLCChannel::NoGroup;
}

/** DMX Total Control: the light, the movement and the beam go in a time. What
 *  would go through its other functions on the way (gobos, wheels, shutter,
 *  prism, modes) steps: at the start to a value, at the end when released */
static bool glides(QLCChannel::Group group)
{
    return group == QLCChannel::Intensity || group == QLCChannel::Pan || group == QLCChannel::Tilt ||
           group == QLCChannel::Beam;
}

void GenericDMXSource::set(quint32 fxi, quint32 ch, uchar value, uint fadeMs)
{
    QMutexLocker locker(&m_mutex);
    const QPair<quint32,quint32> key(fxi, ch);
    m_values[key] = value;
    if (fadeMs > 0 && glides(groupOf(m_doc->fixture(fxi), ch)))
    {
        Fade fade;
        fade.ms = fadeMs;
        m_fades.insert(key, fade);
    }
    else
    {
        m_fades.remove(key);
    }
    m_changed = true;
}

void GenericDMXSource::unset(quint32 fxi, quint32 ch, uint fadeMs)
{
    QMutexLocker locker(&m_mutex);
    const QPair<quint32,quint32> key(fxi, ch);
    m_values.remove(key);
    m_fades.remove(key);
    // the channel is also dropped from its fader at the next writeDMX,
    // otherwise it would keep its last value (DMX Total Control)
    const QLCChannel::Group group = groupOf(m_doc->fixture(fxi), ch);
    m_removed.insert(key, group == QLCChannel::Maintenance || group == QLCChannel::NoGroup ? 0 : fadeMs);
    m_changed = true;
}

void GenericDMXSource::unsetAll()
{
    QMutexLocker locker(&m_mutex);
    // faders are dismissed at the next writeDMX, before writing the values
    // set after this call, so that they are not lost (DMX Total Control)
    m_values.clear();
    m_removed.clear();
    m_fades.clear();
    m_clearRequest = true;
    m_changed = true;
}

bool GenericDMXSource::isLeaving()
{
    QMutexLocker locker(&m_mutex);
    // (or unset since the last tick)
    return m_leaving.isEmpty() == false || m_removed.isEmpty() == false;
}

void GenericDMXSource::setOutputEnabled(bool enable)
{
    m_outputEnabled = enable;
}

bool GenericDMXSource::isOutputEnabled() const
{
    return m_outputEnabled;
}

quint32 GenericDMXSource::channelsCount() const
{
    return m_values.count();
}

QList<SceneValue> GenericDMXSource::channels()
{
    QList<SceneValue> chList;
    QMutableMapIterator <QPair<quint32,quint32>,uchar> it(m_values);
    while (it.hasNext() == true)
    {
        it.next();
        SceneValue sv;
        sv.fxi = it.key().first;
        sv.channel = it.key().second;
        sv.value = it.value();
        chList.append(sv);
    }
    return chList;
}

void GenericDMXSource::writeDMX(MasterTimer* timer, QList<Universe *> ua)
{
    Q_UNUSED(timer);

    QMutexLocker locker(&m_mutex);

    // a new priority: new faders, in their place among the scenes
    if (m_priorityChanged)
    {
        m_priorityChanged = false;
        QMapIterator <quint32, QSharedPointer<GenericFader> > it(m_fadersMap);
        while (it.hasNext() == true)
        {
            it.next();
            if (it.key() < quint32(ua.count()))
                ua[it.key()]->dismissFader(it.value());
        }
        m_fadersMap.clear();
        m_changed = true;
    }

    if (m_clearRequest)
    {
        m_clearRequest = false;

        QMapIterator <quint32, QSharedPointer<GenericFader> > it(m_fadersMap);
        while (it.hasNext() == true)
        {
            it.next();
            quint32 universe = it.key();
            QSharedPointer<GenericFader> fader = it.value();
            // DMX Total Control: the universe may be gone (removed, or
            // another show opened): its fader only leaves the map
            if (universe < quint32(ua.count()))
                ua[universe]->dismissFader(fader);
        }
        m_fadersMap.clear();
        // (what was leaving with a time, at once too: a fader that fades out
        // goes on after requestDelete())
        for (const QSharedPointer<GenericFader> &fader : std::as_const(m_leaving))
            for (Universe *universe : ua)
                universe->dismissFader(fader);
        m_leaving.clear();
    }

    removeUnset(ua);
    startFades(ua);

    if (m_outputEnabled && m_changed)
    {

        QMutableMapIterator <QPair<quint32,quint32>,uchar> it(m_values);
        while (it.hasNext())
        {
            it.next();
            Fixture *fixture = m_doc->fixture(it.key().first);
            if (fixture == NULL)
                continue;

            quint32 channelIndex = it.key().second;
            int universeIndex = floor((fixture->universeAddress() + channelIndex) / 512);

            if (universeIndex >= ua.count())
                continue;

            Universe *universe = ua[universeIndex];

            QSharedPointer<GenericFader> fader = m_fadersMap.value(universe->id(), QSharedPointer<GenericFader>());
            if (fader.isNull())
            {
                fader = newFader(universe);
                m_fadersMap[universe->id()] = fader;
            }

            uchar value = it.value();
            // DMX Total Control: on its way, where it is by now
            auto fade = m_fades.find(it.key());
            if (fade != m_fades.end())
            {
                fade->elapsed += MasterTimer::tick();
                if (fade->elapsed >= fade->ms)
                    m_fades.erase(fade);
                else
                    value = uchar((fade->from + qRound64(qreal(fade->to - fade->from) * fade->elapsed / fade->ms))
                                  >> fade->shift);
            }
            fader->updateChannel(m_doc, universe, fixture->id(), channelIndex, [value](FadeChannel &fc)
            {
                // manual control replaces the playbacks, intensities included
                // (DMX Total Control)
                fc.addFlag(FadeChannel::Override);
                fc.setCurrent(value);
                fc.setTarget(value);
            });
        }
    }
}

/************************************************************************
 * Fades (DMX Total Control)
 ************************************************************************/

QSharedPointer<GenericFader> GenericDMXSource::newFader(Universe *universe) const
{
    const QSharedPointer<GenericFader> fader = m_priority < 0 ? universe->requestFader(Universe::Override)
                                                              : universe->requestFader(Universe::Auto, m_priority, true);
    fader->setHeldFixtures(m_held);
    return fader;
}

void GenericDMXSource::setHeldFixtures(const QSet<quint32> &fixtures)
{
    QMutexLocker locker(&m_mutex);
    if (m_held == fixtures)
        return;
    m_held = fixtures;
    for (const QSharedPointer<GenericFader> &fader : std::as_const(m_fadersMap))
        fader->setHeldFixtures(fixtures);
}

/** The coarse channel of the pair $channel of $fixture is the fine one of, or
 *  QLCChannel::invalid() */
static quint32 coarseOf(const Fixture *fixture, quint32 channel)
{
    const QLCFixtureMode *mode = fixture != nullptr ? fixture->fixtureMode() : nullptr;
    return mode != nullptr ? mode->primaryChannel(channel) : QLCChannel::invalid();
}

void GenericDMXSource::startFades(const QList<Universe*> &ua)
{
    QList<QPair<quint32,quint32>> started;
    for (auto it = m_fades.begin(); it != m_fades.end(); ++it)
    {
        if (it->started)
            continue;
        it->started = true;
        started.append(it.key());
        it->to = m_values.value(it.key());
        it->from = it->to;
        const Fixture *fixture = m_doc->fixture(it.key().first);
        const quint32 address = fixture != nullptr ? fixture->universeAddress() + it.key().second : 0;
        if (fixture == nullptr || address / 512 >= quint32(ua.count()))
            continue;
        // (what goes out has the live mixer on it already: it would dim twice)
        // shortcut: over a scene the live mixer dims it still does, the value
        // before the mixer would have to be kept by the universe
        const QSharedPointer<GenericFader> fader = m_fadersMap.value(address / 512);
        FadeChannel held;
        it->from = fader.isNull() == false && fader->channelCopy(it.key().first, it.key().second, &held)
                       ? uchar(held.current()) : ua.at(address / 512)->preGMValue(int(address % 512));
    }
    // both bytes as one, or the light would shake at each step of the coarse
    // one (either of them may have been set a tick before the other)
    for (const QPair<quint32,quint32> &key : std::as_const(started))
    {
        const Fixture *fixture = m_doc->fixture(key.first);
        for (quint32 channel : { key.second, key.second + 1 })
        {
            auto fine = m_fades.find(qMakePair(key.first, channel));
            const quint32 primary = coarseOf(fixture, channel);
            auto coarse = primary != QLCChannel::invalid() ? m_fades.find(qMakePair(key.first, primary)) : m_fades.end();
            if (fine == m_fades.end() || coarse == m_fades.end() || fine->paired || coarse->paired ||
                fine->ms != coarse->ms)
                continue;
            coarse->paired = fine->paired = true;
            coarse->from = fine->from = (coarse->from << 8) + fine->from;
            coarse->to = fine->to = (coarse->to << 8) + fine->to;
            coarse->elapsed = fine->elapsed = qMin(coarse->elapsed, fine->elapsed);
            coarse->shift = 8;
        }
    }
}

void GenericDMXSource::removeUnset(const QList<Universe*> &ua)
{
    // by fixture and channel, from every fader: the fixture may be deleted
    // already (its channels would keep their last value at its old address),
    // or be in another universe now
    QMap<QPair<quint32, uint>, QSharedPointer<GenericFader>> leaving;
    // what is taken again leaves no more (both bytes of a pair are in its coarse one)
    auto stay = [this](quint32 fixture, quint32 channel) {
        const quint32 primary = coarseOf(m_doc->fixture(fixture), channel);
        for (const QSharedPointer<GenericFader> &fader : std::as_const(m_leaving))
            fader->removeChannel(fixture, primary != QLCChannel::invalid() ? primary : channel);
    };
    for (auto removed = m_removed.cbegin(); removed != m_removed.cend(); ++removed)
    {
        const quint32 fixture = removed.key().first;
        const quint32 channel = removed.key().second;
        // (at once: a scene or an FX starts on it)
        if (removed.value() == 0)
            stay(fixture, channel);
        for (auto it = m_fadersMap.cbegin(); it != m_fadersMap.cend(); ++it)
        {
            if (it.value().isNull())
                continue;
            FadeChannel held;
            // in a time: from where it is, in a fader that fades out to what's
            // below, both bytes of a pair as one
            if (removed.value() > 0 && m_outputEnabled && it.key() < quint32(ua.count()) &&
                m_doc->fixture(fixture) != nullptr && it.value()->channelCopy(fixture, channel, &held))
            {
                QSharedPointer<GenericFader> &fader = leaving[qMakePair(it.key(), removed.value())];
                if (fader.isNull())
                {
                    fader = newFader(ua.at(it.key()));
                    fader->setHandleSecondary(true);
                    m_leaving.append(fader);
                }
                const uchar value = uchar(held.current());
                fader->updateChannel(m_doc, ua.at(it.key()), fixture, channel, [value, channel](FadeChannel &fc)
                {
                    fc.addFlag(FadeChannel::Override);
                    fc.setCurrent(value, fc.channelIndex(channel));
                });
            }
            it.value()->removeChannel(fixture, channel);
        }
    }
    m_removed.clear();
    for (auto it = leaving.cbegin(); it != leaving.cend(); ++it)
    {
        const uint ms = it.key().second;
        it.value()->setFadeOut(true, ms);
        // (a shutter that closed now would cut the light that fades out)
        it.value()->forEachChannel([this, ms](FadeChannel &fc) {
            if (glides(groupOf(m_doc->fixture(fc.fixture()), fc.channel())))
                return;
            fc.setFadeTime(0);
            fc.setDelay(ms);
        });
    }

    m_leaving.removeIf([](const QSharedPointer<GenericFader> &fader) { return fader->deleteRequested(); });
    if (m_leaving.isEmpty())
        return;
    // (its fader would go over the new value)
    for (auto it = m_values.cbegin(); it != m_values.cend(); ++it)
        stay(it.key().first, it.key().second);
}

/************************************************************************
 * Priority (DMX Total Control)
 ************************************************************************/

void GenericDMXSource::setPriority(int priority)
{
    QMutexLocker locker(&m_mutex);
    priority = priority < 0 ? -1 : qMin(priority, 10);
    if (priority == m_priority)
        return;
    m_priority = priority;
    m_priorityChanged = true;
}

int GenericDMXSource::priority() const
{
    return m_priority;
}
