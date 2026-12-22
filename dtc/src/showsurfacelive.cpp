/*
  DMX Total Control
  showsurfacelive.cpp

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

// Parte 2 · 2 «Tras un cierre inesperado»: what the SHOW holds live, for
// the live snapshot (LiveSnapshot), and back after a crash (LiveResume)

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <algorithm>

#include "showsurface.h"
#include "zonemanager.h"
#include "zone.h"

#include "functionparent.h"
#include "fixturegroup.h"
#include "mastertimer.h"
#include "function.h"
#include "doc.h"

/** $ids in their order (the snapshot is the same from one tick to the next) */
static QList<quint32> sortedIds(const QSet<quint32> &ids)
{
    QList<quint32> list(ids.cbegin(), ids.cend());
    std::sort(list.begin(), list.end());
    return list;
}

QJsonObject ShowSurface::liveState(qint64 epochAtClock, const QSet<quint32> &flashes) const
{
    QJsonObject state;
    state.insert("page", m_currentPage);

    // the scenes faders hold up: their level and the speed of their run
    QJsonArray held;
    for (const quint32 fid : sortedIds(heldScenes()))
    {
        Function *f = m_doc->function(fid);
        if (f == nullptr || flashes.contains(fid))
            continue;
        QJsonObject entry({ { "fid", qint64(fid) }, { "type", Function::typeToString(f->type()) },
                            { "name", f->name() } });
        Zone *owner = zoneFor(fid);
        if (owner != nullptr && owner->isHeld(fid))
        {
            entry.insert("zone", qint64(owner->id()));
            entry.insert("level", owner->sceneLevel(fid));
            if (owner->runSpeed(fid) > 0.0)
                entry.insert("speed", owner->runSpeed(fid));
        }
        else
        {
            entry.insert("zone", -1);
            if (m_levels.contains(fid))
                entry.insert("level", m_levels.value(fid));
            if (m_runSpeeds.contains(fid))
                entry.insert("speed", m_runSpeeds.value(fid).given);
        }
        // (paused on its own: «Pausar todo» is one setting of its own)
        entry.insert("paused", f->isPaused() && m_zones->pausedByAll(fid) == false);
        held.append(entry);
    }
    state.insert("held", held);

    QJsonArray speeds;
    for (const int groupId : m_speedOrder)
        speeds.append(QJsonObject({ { "group", groupId }, { "level", m_speedLevels.value(groupId, 0.5) } }));
    state.insert("moveSpeeds", speeds);

    QJsonArray dimmers;
    QList<quint32> dimmed = m_sceneDimmers.keys();
    std::sort(dimmed.begin(), dimmed.end());
    for (const quint32 fid : std::as_const(dimmed))
    {
        Function *f = m_doc->function(fid);
        if (f == nullptr)
            continue;
        dimmers.append(QJsonObject({ { "fid", qint64(fid) }, { "type", Function::typeToString(f->type()) },
                                     { "name", f->name() }, { "dimmer", m_sceneDimmers.value(fid) } }));
    }
    state.insert("sceneDimmers", dimmers);

    // the timers on the wall clock: the program down meanwhile, they counted
    QJsonArray timers;
    QStringList sections = m_timers.keys();
    sections.sort();
    for (const QString &section : std::as_const(sections))
    {
        const Timer timer = m_timers.value(section);
        if (timer.running == false && timer.acc <= 0)
            continue;
        QJsonObject entry({ { "section", section }, { "running", timer.running } });
        if (timer.running)
            entry.insert("originMs", epochAtClock + timer.start - timer.acc);
        else
            entry.insert("elapsedMs", timer.acc);
        timers.append(entry);
    }
    state.insert("timers", timers);
    return state;
}

bool ShowSurface::restoreHold(quint32 fid, qreal level, qreal speed, uint fadeMs)
{
    Function *f = m_doc->function(fid);
    if (f == nullptr)
        return false;
    // (held by no fader of the show any more, it would be held for good)
    if (controlledScenes({ "scene", "sceneRun" }, true).contains(fid) == false)
        return false;
    if (qIsFinite(level) == false)
        level = -1.0;
    if (qIsFinite(speed) == false)
        speed = 0.0;
    speed = speed > 0.0 ? qBound(0.1, speed, 10.0) : 0.0;

    // in its group the group plays it, held up there (Zone::hold), as its
    // fader does
    if (Zone *owner = zoneFor(fid))
    {
        owner->hold(fid, speed, int(fadeMs));
        if (level >= 0.0)
            owner->setSceneLevel(fid, qBound(0.0, level, 1.0));
        slotChanged();
        return owner->isHeld(fid);
    }

    // on its own: its level (and the speed of its run) before it starts, so
    // its first frame isn't at full
    connect(f, SIGNAL(running(quint32)), this, SLOT(slotFunctionRunning(quint32)), Qt::UniqueConnection);
    connect(f, SIGNAL(stopped(quint32)), this, SLOT(slotFunctionStopped(quint32)), Qt::UniqueConnection);
    if (level >= 0.0 || speed <= 0.0)
    {
        m_levels.insert(fid, level >= 0.0 ? qBound(0.0, level, 1.0) : 1.0);
        applySceneLevel(f);
    }
    if (speed > 0.0)
    {
        if (m_runSpeeds.contains(fid) == false)
            m_runSpeeds.insert(fid, RunSpeed{ f->speedFactor(), speed });
        m_runSpeeds[fid].given = speed;
        f->setSpeedFactor(speed);
    }
    if (f->stopped())
        f->start(m_doc->masterTimer(), FunctionParent::master(), 0,
                 f->tempoType() == Function::Beats ? Function::defaultSpeed() : fadeMs, Function::defaultSpeed(),
                 Function::defaultSpeed(), Function::Original, -1.0);
    slotChanged();
    return true;
}

int ShowSurface::restoreMoveSpeeds(const QList<QPair<int, qreal>> &levels)
{
    int count = 0;
    for (const QPair<int, qreal> &entry : levels)
    {
        const int groupId = entry.first;
        if (groupId < -1 || (groupId >= 0 && m_doc->fixtureGroup(quint32(groupId)) == nullptr) ||
            qIsFinite(entry.second) == false)
            continue;
        m_speedLevels.insert(groupId, qBound(0.0, entry.second, 1.0));
        m_speedOrder.removeAll(groupId);
        m_speedOrder.append(groupId);
        count++;
    }
    if (count > 0)
    {
        applyMotion();
        slotChanged();
    }
    return count;
}

/*********************************************************************
 * (w2fix) The Flash of a fader held: nothing of it in the live snapshot
 *********************************************************************/

QString ShowSurface::faderFlashKey(const QVariantMap &item)
{
    // (the same fader from the computer or the phone: its targets)
    return QString::fromUtf8(QJsonDocument(QJsonArray::fromVariantList(faderTargets(item))).toJson(QJsonDocument::Compact));
}

void ShowSurface::faderFlashPressed(const QVariantMap &item)
{
    FaderFlash &flash = m_faderFlashes[faderFlashKey(item)];
    if (flash.count++ == 0)
        flash.since.start();
}

void ShowSurface::faderFlashReleased(const QVariantMap &item)
{
    auto it = m_faderFlashes.find(faderFlashKey(item));
    if (it != m_faderFlashes.end() && --it.value().count <= 0)
        m_faderFlashes.erase(it);
}

bool ShowSurface::faderFlashHeld() const
{
    for (const FaderFlash &flash : m_faderFlashes)
    {
        if (flash.count > 0 && flash.since.isValid() && flash.since.elapsed() < m_faderFlashMaxMs)
            return true;
    }
    return false;
}

bool ShowSurface::restoreTimer(const QString &sectionId, bool running, qint64 elapsedMs)
{
    if (isTimer(sectionId) == false)
        return false;
    Timer timer;
    timer.running = running;
    elapsedMs = qMax(qint64(0), elapsedMs);
    if (running)
        timer.start = clock() - elapsedMs;
    else
        timer.acc = elapsedMs;
    m_timers.insert(sectionId, timer);
    timersEdited();
    return true;
}
