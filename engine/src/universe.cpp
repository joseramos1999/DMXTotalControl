/*
  Q Light Controller Plus
  universe.cpp

  Copyright (c) Massimo Callegari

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

#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QElapsedTimer>
#include <QDebug>
#include <math.h>
#include <cmath>
#include <QColor>

#include "channelmodifier.h"
#include "inputoutputmap.h"
#include "genericfader.h"
#include "fadechannel.h"
#include "qlcioplugin.h"
#include "outputpatch.h"
#include "grandmaster.h"
#include "mastertimer.h"
#include "inputpatch.h"
#include "qlcmacros.h"
#include "outputlayer.h"
#include "universe.h"
#include "function.h"
#include "qlcfile.h"
#include "utils.h"

// (DMX Total Control: RELATIVE_ZERO_8BIT and RELATIVE_ZERO_16BIT in universe.h)

#define KXMLUniverseNormalBlend      QStringLiteral("Normal")
#define KXMLUniverseMaskBlend        QStringLiteral("Mask")
#define KXMLUniverseAdditiveBlend    QStringLiteral("Additive")
#define KXMLUniverseSubtractiveBlend QStringLiteral("Subtractive")

Universe::Universe(quint32 id, GrandMaster *gm, QObject *parent)
    : QThread(parent)
    , m_id(id)
    , m_name(QString("Universe %1").arg(id + 1))
    , m_grandMaster(gm)
    , m_passthrough(false)
    , m_monitor(false)
    , m_currentFaderPriority(INT_MIN)
    , m_htpPriority(UNIVERSE_SIZE, -1)
    , m_inputPatch(NULL)
    , m_fbPatch(NULL)
    , m_channelsMask(new QByteArray(UNIVERSE_SIZE, char(0)))
    , m_modifiedZeroValues(new QByteArray(UNIVERSE_SIZE, char(0)))
    , m_running(false)
#if QT_VERSION < QT_VERSION_CHECK(5, 14, 0)
    , m_fadersMutex(QMutex::Recursive)
#endif
    , m_usedChannels(0)
    , m_totalChannels(0)
    , m_totalChannelsChanged(false)
    , m_intensityChannelsChanged(false)
    , m_preGMValues(new QByteArray(UNIVERSE_SIZE, char(0)))
    , m_postGMValues(new QByteArray(UNIVERSE_SIZE, char(0)))
    , m_lastPostGMValues(new QByteArray(UNIVERSE_SIZE, char(0)))
    , m_blackoutValues(new QByteArray(UNIVERSE_SIZE, char(0)))
    , m_restValues(new QByteArray(UNIVERSE_SIZE, char(0)))
    , m_restMask(new QByteArray(UNIVERSE_SIZE, char(0)))
    , m_writtenChannels(new QByteArray(UNIVERSE_SIZE, char(0)))
    , m_passthroughValues()
{
    // DMX Total Control: the output stage (outputlayer.cpp)
    m_stage.reset(new OutputStage());
    m_lastSent[0] = QByteArray(UNIVERSE_SIZE, char(0));
    m_lastSent[1] = QByteArray(UNIVERSE_SIZE, char(0));
    m_lastSent[2] = QByteArray(UNIVERSE_SIZE, char(0));
    m_modifiers.fill(NULL, UNIVERSE_SIZE);
    m_outputSource.fill(-1, UNIVERSE_SIZE);
    m_outputSourceCount = 0;
    m_rangeFine.fill(-1, UNIVERSE_SIZE);
    m_rangeCoarse.fill(-1, UNIVERSE_SIZE);

    connect(m_grandMaster, SIGNAL(valueChanged(uchar)),
            this, SLOT(slotGMValueChanged()));
}

Universe::~Universe()
{
    if (isRunning() == true)
    {
        // isRunning is inconsistent with m_running,
        // so double check if the thread is really in the run loop
        while (m_running == false)
            usleep(10000);

        m_running = false;
        // DMX Total Control: woken now, not at the end of its wait for a
        // tick (two ticks: 40 ms for each universe, 0.3 s of a frozen
        // window when a show with 8 universes was opened)
        m_semaphore.release(1);
        if (!wait(2000))
        {
            qCritical() << Q_FUNC_INFO << "Universe" << m_id
                        << "thread did not stop within 2 seconds, forcing termination";
            terminate();
            wait();
        }
    }

    delete m_inputPatch;
    int opCount = m_outputPatchList.count();
    for (int i = 0; i < opCount; i++)
    {
        OutputPatch *patch = m_outputPatchList.takeLast();
        delete patch;
    }
    delete m_fbPatch;
}

void Universe::setName(QString name)
{
    if (name.isEmpty())
        m_name = QString("Universe %1").arg(m_id + 1);
    else
        m_name = name;
    emit nameChanged();
}

QString Universe::name() const
{
    return m_name;
}

void Universe::setID(quint32 id)
{
    m_id = id;
}

quint32 Universe::id() const
{
    return m_id;
}

ushort Universe::usedChannels() const
{
    return m_usedChannels;
}

ushort Universe::totalChannels() const
{
    return m_totalChannels;
}

bool Universe::hasChanged() const
{
    bool changed =
        memcmp(m_lastPostGMValues->constData(), m_postGMValues->constData(), m_usedChannels) != 0;
    if (changed)
        memcpy(m_lastPostGMValues->data(), m_postGMValues->constData(), m_usedChannels);
    return changed;
}

void Universe::setPassthrough(bool enable)
{
    if (enable == m_passthrough)
        return;

    qDebug() << "Set universe" << id() << "passthrough to" << enable;

    disconnectInputPatch();

    if (enable && m_passthroughValues.isNull())
    {
        // When passthrough is disabled, we don't release the array, since it's only ~512 B and
        // we would have to synchronize with other threads

        // When enabling passthrough, make sure the array is allocated BEFORE m_passthrough is set to
        // true. That way we only have to check for m_passthrough, and do not need to check
        // m_passthroughValues.isNull()
        m_passthroughValues.reset(new QByteArray(UNIVERSE_SIZE, char(0)));
    }

    m_passthrough = enable;

    connectInputPatch();

    emit passthroughChanged();
}

bool Universe::passthrough() const
{
    return m_passthrough;
}

void Universe::setMonitor(bool enable)
{
    m_monitor = enable;
}

bool Universe::monitor() const
{
    return m_monitor;
}

void Universe::slotGMValueChanged()
{
    {
        for (int i = 0; i < m_intensityChannels.size(); ++i)
        {
            int channel = m_intensityChannels.at(i);
            updatePostGMValue(channel);
        }
    }

    if (m_grandMaster->channelMode() == GrandMaster::AllChannels)
    {
        for (int i = 0; i < m_nonIntensityChannels.size(); ++i)
        {
            int channel = m_nonIntensityChannels.at(i);
            updatePostGMValue(channel);
        }
    }
}

/************************************************************************
 * Faders
 ************************************************************************/

int Universe::faderSortPriority(Universe::FaderPriority priority, int functionPriority, bool afterEqualPriority)
{
    return int(priority) * 100 + qBound(0, functionPriority, 49) * 2 + (afterEqualPriority ? 1 : 0);
}

QSharedPointer<GenericFader> Universe::requestFader(Universe::FaderPriority priority, int functionPriority,
                                                    bool afterEqualPriority)
{
    int insertPos = 0;
    QSharedPointer<GenericFader> fader = QSharedPointer<GenericFader>(new GenericFader());
    fader->setPriority(faderSortPriority(priority, functionPriority, afterEqualPriority));

    {
        QMutexLocker fadersLocker(&m_fadersMutex);
        {
            for (int i = m_faders.count() - 1; i >= 0; i--)
            {
                const QSharedPointer<GenericFader>& f = m_faders.at(i);
                if (!f.isNull() && f->priority() <= fader->priority())
                {
                    insertPos = i + 1;
                    break;
                }
            }
        }

        m_faders.insert(insertPos, fader);

        qDebug() << "[Universe]" << id() << ": Generic fader with priority" << fader->priority()
                 << "registered at pos" << insertPos << ", count" << m_faders.count();
    }
    return fader;
}

void Universe::dismissFader(QSharedPointer<GenericFader> fader)
{
    QMutexLocker fadersLocker(&m_fadersMutex);
    int index = m_faders.indexOf(fader);
    if (index >= 0)
    {
        m_faders.takeAt(index);
        fader.clear();
    }
}

void Universe::requestFaderPriority(QSharedPointer<GenericFader> fader, Universe::FaderPriority priority)
{
    QMutexLocker fadersLocker(&m_fadersMutex);
    if (m_faders.contains(fader) == false)
        return;

    // keep the function priority part of the fader priority
    moveFaderLocked(fader, int(priority) * 100 + fader->priority() % 100);
}

void Universe::setFaderFunctionPriority(QSharedPointer<GenericFader> fader, int functionPriority)
{
    QMutexLocker fadersLocker(&m_fadersMutex);
    if (m_faders.contains(fader) == false)
        return;

    // keep the FaderPriority and the place among equal priorities
    int sortPriority = faderSortPriority(FaderPriority(fader->priority() / 100), functionPriority,
                                         fader->priority() % 2 == 1);
    if (sortPriority != fader->priority())
        moveFaderLocked(fader, sortPriority);
}

bool Universe::isTopOfPriority(const QSharedPointer<GenericFader> &fader,
                               const QList<QSharedPointer<GenericFader>> &ignore)
{
    // DMX Total Control
    QMutexLocker fadersLocker(&m_fadersMutex);
    const int index = m_faders.indexOf(fader);
    if (index < 0)
        return false;

    for (int i = index + 1; i < m_faders.count(); i++)
    {
        const QSharedPointer<GenericFader> &f = m_faders.at(i);
        if (f.isNull() || f->deleteRequested() || f->isFadingOut() || ignore.contains(f))
            continue;
        if (f->priority() == fader->priority())
            return false;
    }
    return true;
}

quint32 Universe::topFunction(quint32 fixtureID, quint32 channel, const QSet<quint32> &among)
{
    // DMX Total Control
    QMutexLocker fadersLocker(&m_fadersMutex);
    quint32 top = Function::invalidId();
    int priority = 0;
    qreal level = -1;
    for (int i = int(m_faders.count()) - 1; i >= 0; i--)
    {
        const QSharedPointer<GenericFader> &f = m_faders.at(i);
        if (f.isNull() || f->deleteRequested() || f->isFadingOut() || among.contains(f->ownerFunctionID()) == false)
            continue;
        if (level >= 0 && f->priority() != priority)
            break;
        FadeChannel fc;
        if (f->channelCopy(fixtureID, channel, &fc) == false)
            continue;
        // (a fade under way: where it goes)
        const qreal its = qMax(fc.target(), fc.current()) * f->intensity();
        if (its > level)
        {
            top = f->ownerFunctionID();
            priority = f->priority();
            level = its;
        }
        // (an Override cuelist takes the place of what is below, HTP too)
        if ((fc.flags() & FadeChannel::HTP) == 0 || (fc.flags() & FadeChannel::MixBelow))
            break;
    }
    return top;
}

void Universe::raiseFader(const QSharedPointer<GenericFader> &fader)
{
    // DMX Total Control
    QMutexLocker fadersLocker(&m_fadersMutex);
    if (m_faders.contains(fader))
        moveFaderLocked(fader, fader->priority());
}

void Universe::moveFaderLocked(QSharedPointer<GenericFader> fader, int sortPriority)
{
    m_faders.removeAll(fader);
    fader->setPriority(sortPriority);

    int insertPos = 0;
    for (int i = m_faders.count() - 1; i >= 0; i--)
    {
        const QSharedPointer<GenericFader> &f = m_faders.at(i);
        if (!f.isNull() && f->priority() <= sortPriority)
        {
            insertPos = i + 1;
            break;
        }
    }
    m_faders.insert(insertPos, fader);

    qDebug() << "[Universe]" << id() << ": Generic fader moved to priority" << sortPriority
             << "at pos" << insertPos << ". Count:" << m_faders.count();
}

QList<QSharedPointer<GenericFader> > Universe::faders()
{
    return m_faders;
}

bool Universe::hasFunctionFaders()
{
    QMutexLocker fadersLocker(&m_fadersMutex);
    for (const QSharedPointer<GenericFader> &fader : std::as_const(m_faders))
    {
        if (!fader.isNull() && fader->parentFunctionID() != Function::invalidId() && fader->deleteRequested() == false)
            return true;
    }
    return false;
}

void Universe::refreshFaderFixtures(const Doc *doc)
{
    // DMX Total Control
    QMutexLocker fadersLocker(&m_fadersMutex);
    for (const QSharedPointer<GenericFader> &fader : std::as_const(m_faders))
    {
        if (fader.isNull() == false)
            fader->refreshFixtures(doc, id());
    }
}

void Universe::setFaderPause(quint32 functionID, bool enable)
{
    QMutexLocker fadersLocker(&m_fadersMutex);
    QMutableListIterator<QSharedPointer<GenericFader> > it(m_faders);
    while (it.hasNext())
    {
        QSharedPointer<GenericFader> fader = it.next();
        if (fader.isNull() || fader->parentFunctionID() != functionID)
            continue;

        fader->setPaused(enable);
    }
}

void Universe::setFaderFadeOut(int fadeTime)
{
    QMutexLocker fadersLocker(&m_fadersMutex);
    foreach (QSharedPointer<GenericFader> fader, m_faders)
    {
        if (!fader.isNull() && fader->parentFunctionID() != Function::invalidId())
            fader->setFadeOut(true, uint(fadeTime));
    }
}

void Universe::tick()
{
    // Keep at most one pending tick to avoid queueing stale work when running late.
    if (m_semaphore.available() == 0)
        m_semaphore.release(1);
    // DMX Total Control: health counters: the last wake wasn't taken yet,
    // this frame is dropped
    else
        m_droppedFrames.fetch_add(1, std::memory_order_relaxed);
}

void Universe::processFaders(uint elapsedMs, bool live)
{
    // DMX Total Control: the whole frame with one layer and the faders as
    // they were when it took it: a patch edit (lockFrames) waits for it to
    // be sent, and moves both before the next one
    QMutexLocker frameLocker(&m_frameMutex);
    // DMX Total Control: the output layer of this frame (the write filter
    // keeps the protected channels for the faders that may fire them)
    takeFrameLayer();
    m_liveFrame = live;

    flushInput();
    zeroIntensityChannels();
    giveInputBack();

    QList<QSharedPointer<GenericFader>> activeFaders;
    {
        QMutexLocker fadersLocker(&m_fadersMutex);
        activeFaders.reserve(m_faders.size());
        QMutableListIterator<QSharedPointer<GenericFader> > it(m_faders);
        while (it.hasNext())
        {
            QSharedPointer<GenericFader> fader = it.next(); //m_faders.at(i);
            if (fader.isNull())
                continue;

            // destroy a fader if it's been requested
            // and it's not fading out
            if (fader->deleteRequested() && !fader->isFadingOut())
            {
                fader->removeAll();
                it.remove();
                fader.clear();
                continue;
            }

            if (fader->isEnabled() == false)
                continue;

            activeFaders.append(fader);
        }
    }

    // faders are sorted by priority: let the higher ones replace HTP values
    m_htpPriority.fill(-1);
    m_writtenChannels->fill(0);
    // DMX Total Control: each channel of a fader says whether it may fire
    m_writeMayFire = false;
    // DMX Total Control: «Fijar»: the scenes say it again in every frame
    if (m_holding)
    {
        m_holding = false;
        for (Hold &hold : m_holds)
        {
            m_holding = m_holding || hold.free < 1.0;
            hold = { 1.0, hold.free, -1, hold.priority };
        }
    }
    foreach (const QSharedPointer<GenericFader> &fader, activeFaders)
    {
        m_currentFaderPriority = fader->priority();
        fader->write(this, elapsedMs);
    }
    // writes coming from outside the faders keep the plain HTP behaviour
    m_currentFaderPriority = INT_MIN;
    m_writeMayFire = false;

    restUnwrittenChannels();

    // DMX Total Control: what the faders allowed to fire wrote in this frame
    // on the protected channels (before the mixer, the grand master and the
    // passthrough: none of them ever fires one)
    if (m_frameRoles != nullptr)
    {
        QMutexLocker outputLocker(&m_outputMutex);
        m_stage->captureSources(m_frameRoles, m_preGMValues->constData(), m_writtenChannels->constData());
    }

    // DMX Total Control: the DMX that comes in, below the live mixer
    applyInputLayer(elapsedMs);

    // DMX Total Control: the live mixer, on top of everything
    QSharedPointer<const MixerLayer> mixer;
    {
        QMutexLocker mixerLocker(&m_mixerMutex);
        mixer = m_mixerLayer;
    }
    if (mixer.isNull() == false)
        applyMixerLayer(*mixer);

    // DMX Total Control: the output stage (parks, show stop, the effect
    // gate), the swaps, and the frames to the outputs (outputlayer.cpp)
    sendFrame(elapsedMs);
}

void Universe::run()
{
    m_running = true;
    // DMX Total Control: never more than 40 ms without a look at the
    // special effects that fire (the watchdog below)
    int timeout = qMin(int(MasterTimer::tick()) * 2, 40);
    QElapsedTimer elapsedTimer;
    elapsedTimer.start();
    m_gateTimer.start();

    qDebug() << "Universe thread started" << id();

    while (m_running)
    {
        if (m_semaphore.tryAcquire(1, timeout) == false)
        {
            //qWarning() << "Semaphore not acquired on universe" << id();
            // DMX Total Control: no frame (the timer stopped, a frame
            // skipped): an effect that fires is still cut at its time. The
            // outputs keep sending their last frame
            if (m_running && m_stage->anyFiring())
                watchdog(true, 0);
            continue;
        }
        // DMX Total Control: woken to stop (the destructor): no frame
        if (m_running == false)
            break;
#if 0
        if (m_faders.count())
            qDebug() << "<<<<<<<< UNIVERSE TICK - id" << id() << "faders:" << m_faders.count();
#endif
        const qint64 elapsedNs = elapsedTimer.nsecsElapsed();
        elapsedTimer.restart();
        uint elapsedMs = uint((elapsedNs + 500000) / 1000000);
        if (elapsedMs == 0)
            elapsedMs = 1;

        processFaders(elapsedMs, true);
        // DMX Total Control: health counters: a live frame (never the
        // offline render, renderFrame)
        m_framesDone.fetch_add(1, std::memory_order_relaxed);
    }

    qDebug() << "Universe thread stopped" << id();
}

/************************************************************************
 * Values
 ************************************************************************/

void Universe::reset()
{
    // DMX Total Control: the faders of the functions of the show that is
    // gone (a cuelist releasing, a scene fading out) go with them: their
    // channels lose their rest values below, so a fade out to "what's below"
    // would stop where it is and the channel would keep that value for good.
    // The DMX sources (the programmer...) keep their faders
    {
        QMutexLocker fadersLocker(&m_fadersMutex);
        QMutableListIterator<QSharedPointer<GenericFader> > it(m_faders);
        while (it.hasNext())
        {
            QSharedPointer<GenericFader> fader = it.next();
            if (fader.isNull() || fader->parentFunctionID() != Function::invalidId())
                it.remove();
        }
    }

    // DMX Total Control: no fixture owns the channels any more (File > New):
    // no rest values (they would be written back every frame), no swaps
    resetChannelCapabilities();

    m_preGMValues->fill(0);
    m_blackoutValues->fill(0);

    if (m_passthrough)
        (*m_postGMValues) = (*m_passthroughValues);
    else
        m_postGMValues->fill(0);

    m_modifiers.fill(NULL, UNIVERSE_SIZE);
    // DMX Total Control: no range pairs either
    m_rangeFine.fill(-1, UNIVERSE_SIZE);
    m_rangeCoarse.fill(-1, UNIVERSE_SIZE);
    m_passthrough = false; // not releasing m_passthroughValues, see comment in setPassthrough

    // DMX Total Control: the effects start again (Fresh: a source that
    // holds one doesn't fire it), and the next frame goes out whole
    {
        QMutexLocker outputLocker(&m_outputMutex);
        m_stage->reset();
        // (what was programmed, Blind, was for those fixtures)
        m_preview.clear();
    }
    m_forceDump = true;
}

void Universe::reset(int address, int range)
{
    if (address >= UNIVERSE_SIZE)
        return;

    if (address + range > UNIVERSE_SIZE)
       range = UNIVERSE_SIZE - address;

    memset(m_preGMValues->data() + address, 0, range * sizeof(*m_preGMValues->data()));
    memset(m_blackoutValues->data() + address, 0, range * sizeof(*m_blackoutValues->data()));
    memcpy(m_postGMValues->data() + address, m_modifiedZeroValues->data() + address, range * sizeof(*m_postGMValues->data()));

    applyPassthroughValues(address, range);
}

void Universe::applyPassthroughValues(int address, int range)
{
    if (!m_passthrough)
        return;

    for (int i = address; i < address + range && i < UNIVERSE_SIZE; i++)
    {
        if (static_cast<uchar>(m_postGMValues->at(i)) < static_cast<uchar>(m_passthroughValues->at(i))) // HTP merge
        {
            (*m_postGMValues)[i] = (*m_passthroughValues)[i];
        }
    }
}

void Universe::zeroIntensityChannels()
{
    updateIntensityChannelsRanges();
    int const* channels = m_intensityChannelsRanges.constData();
    for (int i = 0; i < m_intensityChannelsRanges.size(); ++i)
    {
        short channel = channels[i] >> 16;
        short size = channels[i] & 0xffff;

        reset(channel, size);
    }
}

void Universe::restUnwrittenChannels()
{
    const char *written = m_writtenChannels->constData();
    const char *mask = m_restMask->constData();
    for (int ch = 0; ch < m_usedChannels; ch++)
    {
        if (mask[ch] == 0 || written[ch] || (m_channelsMask->at(ch) & HTP))
            continue;

        // (in blackout too: also when it never left its rest value)
        char rest = m_restValues->at(ch);
        if (m_blackoutValues->at(ch) != rest)
            (*m_blackoutValues)[ch] = rest;
        if (m_preGMValues->at(ch) == rest)
            continue;

        (*m_preGMValues)[ch] = rest;
        (*m_blackoutValues)[ch] = rest;
        updatePostGMValue(ch);
    }
}

QHash<int, uchar> Universe::intensityChannels()
{
    QHash <int, uchar> intensityList;
    for (int i = 0; i < m_intensityChannels.size(); ++i)
    {
        int channel = m_intensityChannels.at(i);
        intensityList[channel] = m_preGMValues->at(channel);
    }
    return intensityList;
}

uchar Universe::postGMValue(int address) const
{
    if (address >= m_postGMValues->size())
        return 0;

    return uchar(m_postGMValues->at(address));
}

const QByteArray* Universe::postGMValues() const
{
    return m_postGMValues.data();
}

Universe::BlendMode Universe::stringToBlendMode(QString mode)
{
    if (mode == KXMLUniverseNormalBlend)
        return NormalBlend;
    else if (mode == KXMLUniverseMaskBlend)
        return MaskBlend;
    else if (mode == KXMLUniverseAdditiveBlend)
        return AdditiveBlend;
    else if (mode == KXMLUniverseSubtractiveBlend)
        return SubtractiveBlend;

    return NormalBlend;
}

QString Universe::blendModeToString(Universe::BlendMode mode)
{
    switch(mode)
    {
        default:
        case NormalBlend:
            return QString(KXMLUniverseNormalBlend);
        break;
        case MaskBlend:
            return QString(KXMLUniverseMaskBlend);
        break;
        case AdditiveBlend:
            return QString(KXMLUniverseAdditiveBlend);
        break;
        case SubtractiveBlend:
            return QString(KXMLUniverseSubtractiveBlend);
        break;
    }
}

const QByteArray Universe::preGMValues() const
{
    return *m_preGMValues;
}

uchar Universe::preGMValue(int address) const
{
    if (address < 0 || address >= m_preGMValues->size())
        return 0U;

    return static_cast<uchar>(m_preGMValues->at(address));
}

uchar Universe::valueBelow(int address) const
{
    if (address < 0 || address >= m_preGMValues->size())
        return 0U;

    if (m_restMask->at(address) && m_writtenChannels->at(address) == 0 &&
        (m_channelsMask->at(address) & HTP) == 0)
        return static_cast<uchar>(m_restValues->at(address));

    return static_cast<uchar>(m_preGMValues->at(address));
}

uchar Universe::applyGM(int channel, uchar value)
{
    // DMX Total Control: a fixture protected from the grand master
    if (m_channelsMask->at(channel) & NoGrandMaster)
        return value;

    if ((m_grandMaster->channelMode() == GrandMaster::Intensity && m_channelsMask->at(channel) & Intensity) ||
        (m_grandMaster->channelMode() == GrandMaster::AllChannels))
    {
        if (m_grandMaster->valueMode() == GrandMaster::Limit)
            value = MIN(value, m_grandMaster->value());
        else
            value = char(floor((double(value) * m_grandMaster->fraction()) + 0.5));
    }

    return value;
}

uchar Universe::applyModifiers(int channel, uchar value)
{
    if (m_modifiers.at(channel) != NULL)
        return m_modifiers.at(channel)->getValue(value);

    return value;
}

uchar Universe::applyPassthrough(int channel, uchar value)
{
    if (m_passthrough)
    {
        const uchar passthroughValue = static_cast<uchar>(m_passthroughValues->at(channel));
        if (value < passthroughValue) // HTP merge
        {
            return passthroughValue;
        }
    }

    return value;
}

void Universe::updatePostGMValue(int channel)
{
    // DMX Total Control: a coarse channel with a range and its fine channel
    // go out together, as one 16-bit value
    if (channel >= 0 && channel < UNIVERSE_SIZE)
    {
        const int coarse = m_rangeFine.at(channel) >= 0 ? channel : m_rangeCoarse.at(channel);
        if (coarse >= 0 && updatePostGMPair(coarse))
            return;
    }

    uchar value = preGMValue(channel);

    if (value != 0)
        value = applyGM(channel, value);

    value = applyModifiers(channel, value);
    value = applyPassthrough(channel, value);

    (*m_postGMValues)[channel] = static_cast<char>(value);
}

int Universe::rangeOf16(const ChannelModifier *modifier, int value)
{
    // DMX Total Control: a range is a straight line from 0 to 255: from
    // getValue(0) to getValue(255), over the 16 bits
    if (modifier == NULL)
        return -1;
    const QList<QPair<uchar, uchar>> map = modifier->modifierMap();
    if (map.count() != 2 || map.first().first != 0 || map.last().first != 255)
        return -1;
    const qint64 from = qint64(map.first().second) * 257;
    const qint64 to = qint64(map.last().second) * 257;
    const qint64 v = qBound(0, value, 65535);
    return int(from + ((to - from) * v + (to >= from ? 32767 : -32767)) / 65535);
}

bool Universe::updatePostGMPair(int coarse)
{
    // (read once: a patch edit in another thread may drop the pair meanwhile,
    // then each channel goes on its own)
    const int fine = coarse >= 0 && coarse < UNIVERSE_SIZE ? m_rangeFine.at(coarse) : -1;
    if (fine < 0 || fine >= UNIVERSE_SIZE)
        return false;
    uchar high = preGMValue(coarse), low = preGMValue(fine);
    if (high != 0)
        high = applyGM(coarse, high);
    if (low != 0)
        low = applyGM(fine, low);
    const int out = qMax(0, rangeOf16(m_modifiers.at(coarse), (int(high) << 8) | int(low)));
    (*m_postGMValues)[coarse] = static_cast<char>(applyPassthrough(coarse, uchar(out >> 8)));
    (*m_postGMValues)[fine] = static_cast<char>(applyPassthrough(fine, uchar(out & 0xFF)));
    return true;
}

/************************************************************************
 * Patches
 ************************************************************************/

bool Universe::isPatched() const
{
    if (m_inputPatch != NULL || m_outputPatchList.count() || m_fbPatch != NULL)
        return true;

    return false;
}

bool Universe::setInputPatch(QLCIOPlugin *plugin,
                             quint32 input, QLCInputProfile *profile,
                             const QString &expectedName)
{
    qDebug() << "[Universe] setInputPatch - ID:" << m_id << ", plugin:" << ((plugin == NULL)?"None":plugin->name())
             << ", input:" << input << ", profile:" << ((profile == NULL)?"None":profile->name());
    if (m_inputPatch == NULL)
    {
        if (plugin == NULL || input == QLCIOPlugin::invalidLine())
            return true;

        m_inputPatch = new InputPatch(m_id, this);
        connectInputPatch();
    }
    else
    {
        if (input == QLCIOPlugin::invalidLine())
        {
            disconnectInputPatch();
            delete m_inputPatch;
            m_inputPatch = NULL;
            emit inputPatchChanged();
            return true;
        }
    }

    if (m_inputPatch != NULL)
    {
        // (DMX Total Control: with the name of its line)
        bool result = m_inputPatch->set(plugin, input, profile, expectedName);
        emit inputPatchChanged();
        return result;
    }

    return true;
}

bool Universe::setOutputPatch(QLCIOPlugin *plugin, quint32 output, int index, const QString &expectedName,
                              bool blackout)
{
    if (index < 0)
        return false;

    qDebug() << "[Universe] setOutputPatch - ID:" << m_id
             << ", plugin:" << ((plugin == NULL) ? "None" : plugin->name()) << ", output:" << output;

    // replace or delete an existing patch
    if (index < m_outputPatchList.count())
    {
        if (plugin == NULL || output == QLCIOPlugin::invalidLine())
        {
            // need to delete an existing patch
            // DMX Total Control: what the show asked for after it, one place
            // less too
            const int place = requestIndexOfLive(index);
            for (RequestedPatch &asked : m_requested)
            {
                if (asked.role == RequestedPatch::Output && asked.index > place)
                    asked.index--;
            }
            OutputPatch *patch = NULL;
            {
                // (DMX Total Control: its thread goes through them to send)
                QMutexLocker locker(&m_outputMutex);
                patch = m_outputPatchList.takeAt(index);
            }
            delete patch;
            emit outputPatchesCountChanged();
            return true;
        }

        // DMX Total Control: out of the list meanwhile, its thread may be
        // sending (the others go on: a line can take a while to open)
        OutputPatch *patch = NULL;
        {
            QMutexLocker locker(&m_outputMutex);
            patch = m_outputPatchList.takeAt(index);
        }
        bool result = patch->set(plugin, output, expectedName);
        {
            QMutexLocker locker(&m_outputMutex);
            m_outputPatchList.insert(index, patch);
        }
        emit outputPatchChanged();
        return result;
    }
    else
    {
        if (plugin == NULL || output == QLCIOPlugin::invalidLine())
            return false;

        // add a new patch
        OutputPatch *patch = new OutputPatch(m_id, this);
        patch->setBlackout(blackout);
        bool result = patch->set(plugin, output, expectedName);
        {
            QMutexLocker locker(&m_outputMutex);
            m_outputPatchList.append(patch);
        }
        emit outputPatchesCountChanged();
        return result;
    }

    return false;
}

bool Universe::setFeedbackPatch(QLCIOPlugin *plugin, quint32 output, const QString &expectedName)
{
    qDebug() << Q_FUNC_INFO << "plugin:" << plugin << "output:" << output;
    if (m_fbPatch == NULL)
    {
        if (plugin == NULL || output == QLCIOPlugin::invalidLine())
            return false;

        m_fbPatch = new OutputPatch(m_id, this);
    }
    else
    {
        if (plugin == NULL || output == QLCIOPlugin::invalidLine())
        {
            delete m_fbPatch;
            m_fbPatch = NULL;
            emit hasFeedbackChanged();
            return true;
        }
    }
    if (m_fbPatch != NULL)
    {
        // (DMX Total Control: with the name of its line, as the outputs)
        bool result = m_fbPatch->set(plugin, output, expectedName);
        emit hasFeedbackChanged();
        return result;
    }

    return false;
}

bool Universe::hasFeedback() const
{
    return m_fbPatch != NULL ? true : false;
}

InputPatch *Universe::inputPatch() const
{
    return m_inputPatch;
}

OutputPatch *Universe::outputPatch(int index) const
{
    if (index < 0 || index >= m_outputPatchList.count())
        return NULL;

    return m_outputPatchList.at(index);
}

int Universe::outputPatchesCount() const
{
    return m_outputPatchList.count();
}

OutputPatch *Universe::feedbackPatch() const
{
    return m_fbPatch;
}

QByteArray Universe::outputValues(bool blackout) const
{
    // DMX Total Control: what the outputs get, with the output stage
    // (outputlayer.cpp) and the swapped channels (pan/tilt)
    const QSharedPointer<const OutputLayer> layer = outputLayer();
    return composeFrame(blackout, layer.data());
}

void Universe::flushInput()
{
    if (m_inputPatch == NULL)
        return;

    m_inputPatch->flush(m_id);
}

/************************************************************************
 * DMX Total Control: patches asked for and not made
 ************************************************************************/

Universe::RequestedPatch *Universe::requested(int role, int index)
{
    for (RequestedPatch &patch : m_requested)
    {
        if (patch.role == role && patch.index == index)
            return &patch;
    }
    return NULL;
}

void Universe::setRequestedPatch(const RequestedPatch &patch)
{
    if (RequestedPatch *same = requested(patch.role, patch.index))
        *same = patch;
    else
        m_requested.append(patch);
}

bool Universe::clearRequestedPatch(int role, int index)
{
    for (int i = 0; i < m_requested.size(); i++)
    {
        if (m_requested.at(i).role == role && m_requested.at(i).index == index)
        {
            m_requested.removeAt(i);
            return true;
        }
    }
    return false;
}

void Universe::clearRequestedPatches()
{
    m_requested.clear();
}

QList<Universe::RequestedPatch> Universe::requestedPatches() const
{
    return m_requested;
}

OutputPatch *Universe::fallbackOutputPatch(int index) const
{
    // (a plugin that isn't there made no patch: the ones after it moved up)
    int at = index;
    for (const RequestedPatch &patch : m_requested)
    {
        if (patch.role == RequestedPatch::Output && patch.pluginMissing && patch.index < index)
            at--;
    }
    return outputPatch(at);
}

int Universe::requestIndexOfLive(int live) const
{
    // (the smallest place in the show that isn't a request without a patch
    // and has $live of them before it)
    auto noPatch = [this](int index) {
        for (const RequestedPatch &patch : m_requested)
        {
            if (patch.role == RequestedPatch::Output && patch.pluginMissing && patch.index == index)
                return true;
        }
        return false;
    };
    int seen = 0;
    for (int index = 0; index <= live + m_requested.size(); index++)
    {
        if (noPatch(index))
            continue;
        if (seen == live)
            return index;
        seen++;
    }
    return live;
}

void Universe::slotInputValueChanged(quint32 universe, quint32 channel, uchar value, const QString &key)
{
    if (m_passthrough)
    {
        if (universe == m_id)
        {
            if (channel >= UNIVERSE_SIZE)
                return;

            if (channel >= m_usedChannels)
                m_usedChannels = channel + 1;

            (*m_passthroughValues)[channel] = value;

            updatePostGMValue(channel);
        }
    }
    else
        emit inputValueChanged(universe, channel, value, key);
}

void Universe::connectInputPatch()
{
    if (m_inputPatch == NULL)
        return;

    if (!m_passthrough)
        connect(m_inputPatch, SIGNAL(inputValueChanged(quint32,quint32,uchar,const QString&)),
                this, SIGNAL(inputValueChanged(quint32,quint32,uchar,QString)));
    else
        connect(m_inputPatch, SIGNAL(inputValueChanged(quint32,quint32,uchar,const QString&)),
                this, SLOT(slotInputValueChanged(quint32,quint32,uchar,const QString&)));
}

void Universe::disconnectInputPatch()
{
    if (m_inputPatch == NULL)
        return;

    if (!m_passthrough)
        disconnect(m_inputPatch, SIGNAL(inputValueChanged(quint32,quint32,uchar,const QString&)),
                this, SIGNAL(inputValueChanged(quint32,quint32,uchar,QString)));
    else
        disconnect(m_inputPatch, SIGNAL(inputValueChanged(quint32,quint32,uchar,const QString&)),
                this, SLOT(slotInputValueChanged(quint32,quint32,uchar,const QString&)));
}

/************************************************************************
 * Channels capabilities
 ************************************************************************/

void Universe::setChannelCapability(ushort channel, QLCChannel::Group group, ChannelType forcedType)
{
    if (channel >= (ushort)m_channelsMask->length())
        return;

    if (Utils::vectorRemove(m_intensityChannels, channel))
        m_intensityChannelsChanged = true;
    Utils::vectorRemove(m_nonIntensityChannels, channel);

    if (forcedType != Undefined)
    {
        (*m_channelsMask)[channel] = char(forcedType);
        if ((forcedType & HTP) == HTP)
        {
            //qDebug() << "--- Channel" << channel << "forced type HTP";
            Utils::vectorSortedAddUnique(m_intensityChannels, channel);
            m_intensityChannelsChanged = true;
            if (group == QLCChannel::Intensity)
            {
                //qDebug() << "--- Channel" << channel << "Intensity + HTP";
                (*m_channelsMask)[channel] = char(HTP | Intensity);
            }
        }
        else if ((forcedType & LTP) == LTP)
        {
            //qDebug() << "--- Channel" << channel << "forced type LTP";
            Utils::vectorSortedAddUnique(m_nonIntensityChannels, channel);
        }
    }
    else
    {
        if (group == QLCChannel::Intensity)
        {
            //qDebug() << "--- Channel" << channel << "Intensity + HTP";
            (*m_channelsMask)[channel] = char(HTP | Intensity);
            Utils::vectorSortedAddUnique(m_intensityChannels, channel);
            m_intensityChannelsChanged = true;
        }
        else
        {
            //qDebug() << "--- Channel" << channel << "LTP";
            (*m_channelsMask)[channel] = char(LTP);
            Utils::vectorSortedAddUnique(m_nonIntensityChannels, channel);
        }
    }

    // DMX Total Control: in blackout an HTP channel sends 0, an LTP one
    // stays where it is: at its rest value until a fader writes it
    if ((m_channelsMask->at(channel) & HTP) == HTP)
        (*m_blackoutValues)[channel] = 0;
    else if (m_restMask->at(channel))
        (*m_blackoutValues)[channel] = m_restValues->at(channel);

    // qDebug() << Q_FUNC_INFO << "Channel:" << channel << "mask:" << QString::number(m_channelsMask->at(channel), 16);
    if (channel >= m_totalChannels)
    {
        m_totalChannels = channel + 1;
        m_totalChannelsChanged = true;
    }
}

uchar Universe::channelCapabilities(ushort channel) const
{
    if (channel >= (ushort)m_channelsMask->length())
        return Undefined;

    return m_channelsMask->at(channel);
}

void Universe::setChannelDefaultValue(ushort channel, uchar value)
{
    if (channel >= m_totalChannels)
    {
        m_totalChannels = channel + 1;
        m_totalChannelsChanged = true;
    }

    if (channel >= m_usedChannels)
        m_usedChannels = channel + 1;

    (*m_preGMValues)[channel] = value;
    updatePostGMValue(channel);

    // DMX Total Control: where the channel goes back when no fader writes it,
    // and where an LTP channel stays in blackout (pan, tilt, zoom...: the
    // heads don't move when the light goes)
    if (channel < UNIVERSE_SIZE)
    {
        (*m_restValues)[channel] = char(value);
        (*m_restMask)[channel] = 1;
        if ((m_channelsMask->at(channel) & HTP) == 0)
            (*m_blackoutValues)[channel] = char(value);
    }
}

void Universe::setChannelModifier(ushort channel, ChannelModifier *modifier)
{
    if (channel >= (ushort)m_modifiers.count())
        return;

    // DMX Total Control: its range pair is set again after it (setChannelFine)
    dropRangePair(channel);
    m_modifiers[channel] = modifier;

    if (modifier != NULL)
    {
        (*m_modifiedZeroValues)[channel] = modifier->getValue(0);

        if (channel >= m_totalChannels)
        {
            m_totalChannels = channel + 1;
            m_totalChannelsChanged = true;
        }

        if (channel >= m_usedChannels)
            m_usedChannels = channel + 1;
    }

    updatePostGMValue(channel);
}

ChannelModifier *Universe::channelModifier(ushort channel)
{
    if (channel >= (ushort)m_modifiers.count())
        return NULL;

    return m_modifiers.at(channel);
}

void Universe::setChannelFollowsDimmer(ushort channel, bool follows)
{
    if (channel >= (ushort)m_channelsMask->length())
        return;

    char mask = m_channelsMask->at(channel);
    (*m_channelsMask)[channel] = follows ? char(mask | Intensity) : char(mask & ~Intensity);
    updatePostGMValue(channel);
}

void Universe::setChannelProtectedFromGrandMaster(ushort channel, bool protect)
{
    if (channel >= (ushort)m_channelsMask->length())
        return;

    char mask = m_channelsMask->at(channel);
    (*m_channelsMask)[channel] = protect ? char(mask | NoGrandMaster) : char(mask & ~NoGrandMaster);
    updatePostGMValue(channel);
}

void Universe::setChannelCarriesLight(ushort channel, bool carries)
{
    if (channel >= (ushort)m_channelsMask->length())
        return;

    char mask = m_channelsMask->at(channel);
    (*m_channelsMask)[channel] = carries ? char(mask | CarriesLight) : char(mask & ~CarriesLight);
}

void Universe::setOutputSource(ushort channel, int source)
{
    if (channel >= UNIVERSE_SIZE || source >= UNIVERSE_SIZE)
        return;

    source = source == int(channel) ? -1 : source;
    if (m_outputSource.at(channel) == source)
        return;

    m_outputSourceCount += (source >= 0 ? 1 : 0) - (m_outputSource.at(channel) >= 0 ? 1 : 0);
    m_outputSource[channel] = source;
    if (channel >= m_usedChannels)
        m_usedChannels = channel + 1;
}

void Universe::dropRangePair(int channel)
{
    if (channel < 0 || channel >= UNIVERSE_SIZE)
        return;
    const int coarse = m_rangeFine.at(channel) >= 0 ? channel : m_rangeCoarse.at(channel);
    if (coarse < 0)
        return;
    const int fine = m_rangeFine.at(coarse);
    // (the link back first: a frame that reads the fine channel then finds
    // no pair, rather than a pair with no fine channel)
    m_rangeCoarse[fine] = -1;
    m_rangeFine[coarse] = -1;
    // each one on its own again: its zero and its value through its own modifier
    for (int ch : { coarse, fine })
    {
        (*m_modifiedZeroValues)[ch] = m_modifiers.at(ch) != NULL ? char(m_modifiers.at(ch)->getValue(0)) : char(0);
        updatePostGMValue(ch);
    }
}

void Universe::setChannelFine(ushort coarse, int fine)
{
    if (coarse >= UNIVERSE_SIZE)
        return;
    dropRangePair(coarse);
    if (fine < 0 || fine >= UNIVERSE_SIZE || fine == int(coarse))
        return;
    dropRangePair(fine);
    // only a range (an inverted one too); without one, each byte as it is
    const ChannelModifier *modifier = m_modifiers.at(coarse);
    const int zero = rangeOf16(modifier, 0);
    if (zero < 0)
        return;
    m_rangeFine[coarse] = short(fine);
    m_rangeCoarse[fine] = short(coarse);
    (*m_modifiedZeroValues)[coarse] = char(zero >> 8);
    (*m_modifiedZeroValues)[fine] = char(zero & 0xFF);
    if (fine >= int(m_usedChannels))
        m_usedChannels = ushort(fine + 1);
    updatePostGMPair(coarse);
}

void Universe::resetChannelCapabilities()
{
    for (int ch = 0; ch < m_totalChannels; ch++)
    {
        setChannelCapability(ushort(ch), QLCChannel::NoGroup);
        setChannelModifier(ushort(ch), NULL);
        (*m_modifiedZeroValues)[ch] = 0;
        setOutputSource(ushort(ch), -1);
        (*m_preGMValues)[ch] = 0;
        (*m_blackoutValues)[ch] = 0;
        (*m_restMask)[ch] = 0;
        (*m_restValues)[ch] = 0;
        updatePostGMValue(ch);
    }
}

void Universe::updateIntensityChannelsRanges()
{
    if (!m_intensityChannelsChanged)
        return;

    m_intensityChannelsChanged = false;

    m_intensityChannelsRanges.clear();
    short currentPos = -1;
    short currentSize = 0;

    for (int i = 0; i < m_intensityChannels.size(); ++i)
    {
        int channel = m_intensityChannels.at(i);
        if (currentPos + currentSize == channel)
            ++currentSize;
        else
        {
            if (currentPos != -1)
                m_intensityChannelsRanges.append((currentPos << 16) | currentSize);
            currentPos = channel;
            currentSize = 1;
        }
    }
    if (currentPos != -1)
        m_intensityChannelsRanges.append((currentPos << 16) | currentSize);

    qDebug() << Q_FUNC_INFO << ":" << m_intensityChannelsRanges.size() << "ranges";
}

/****************************************************************************
 * Writing
 ****************************************************************************/

qreal Universe::holdPosition(quint32 address, FadeChannel &fc, bool held, bool leaving, qreal progress, qreal level)
{
    if (held)
        m_holding = true;
    if (m_holding == false || address >= quint32(m_holds.count()))
        return 1.0;
    Hold &hold = m_holds[address];
    const int priority = (m_currentFaderPriority % 100) / 2;
    // (the movements of a higher priority: what is below doesn't hold them)
    const qreal below = held && priority > hold.priority ? 1.0 : hold.free;
    // the movement goes or comes back with the fade of the value. But a scene
    // that comes in starts where the head is, its movement in it: held, that
    // movement stops at once and there is no jump (a step of a chaser starts
    // at the value of the step before, without it)
    const qreal start = fc.moveStart() < 0 ? hold.last : fc.moveStart();
    qreal free = 0.0;
    if (held == false || leaving || (fc.flags() & FadeChannel::CrossFade))
        free = start + ((leaving ? below : held ? 0.0 : 1.0) - start) * progress;
    fc.setMove(start, free);
    hold.free = below + (free - below) * level;
    if (held)
        hold.priority = qMax(hold.priority, priority);
    else if (hold.free < 1.0)
        hold.priority = qMax(hold.priority, hold.was);
    return free;
}

qreal Universe::moveLevel(quint32 address) const
{
    if (m_holding == false || address >= quint32(m_holds.count()))
        return 1.0;
    const Hold &hold = m_holds.at(address);
    return (m_currentFaderPriority % 100) / 2 > hold.priority ? 1.0 : hold.free;
}

bool Universe::htpWins(int address, quint32 value, quint32 currentValue)
{
    // a higher priority fader replaces the value set by lower ones;
    // equal priorities merge as usual (highest takes precedence)
    int &channelPriority = m_htpPriority[address];
    if (m_currentFaderPriority > channelPriority)
    {
        channelPriority = m_currentFaderPriority;
        return true;
    }
    return value >= currentValue;
}

bool Universe::write(int address, uchar value, bool forceLTP)
{
    Q_ASSERT(address < UNIVERSE_SIZE);

    // DMX Total Control: a protected special effect only from a fader that
    // may fire it (nothing changes: not even the HTP priority)
    if (writeDenied(address))
        return false;

    //qDebug() << "[Universe]" << id() << ": write channel" << address << ", value:" << value;

    if (address >= m_usedChannels)
        m_usedChannels = address + 1;

    if (m_channelsMask->at(address) & HTP)
    {
        if (forceLTP == false && htpWins(address, value, (uchar)m_preGMValues->at(address)) == false)
        {
            return false;
        }
        // DMX Total Control: a forced value (live edits) still yields to the
        // faders of a higher priority that come after it
        if (forceLTP && m_currentFaderPriority != INT_MIN && m_currentFaderPriority > m_htpPriority[address])
            m_htpPriority[address] = m_currentFaderPriority;
    }
    else
    {
        // preserve non HTP channels for blackout
        (*m_blackoutValues)[address] = char(value);
    }

    (*m_preGMValues)[address] = char(value);
    (*m_writtenChannels)[address] = 1;

    updatePostGMValue(address);

    return true;
}

bool Universe::writeMultiple(int address, quint32 value, int channelCount)
{
    for (int i = 0; i < channelCount; i++)
    {
        // DMX Total Control: a protected special effect only from a fader
        // that may fire it
        if (writeDenied(address + i))
            continue;

        //qDebug() << "[Universe]" << id() << ": write channel" << (address + i) << ", value:" << QString::number(((uchar *)&value)[channelCount - 1 - i]);

        // preserve non HTP channels for blackout
        if ((m_channelsMask->at(address + i) & HTP) == 0)
            (*m_blackoutValues)[address + i] = ((uchar *)&value)[channelCount - 1 - i];

        (*m_preGMValues)[address + i] = ((uchar *)&value)[channelCount - 1 - i];
        (*m_writtenChannels)[address + i] = 1;

        updatePostGMValue(address + i);
    }

    return true;
}

bool Universe::writeRelative(int address, quint32 value, int channelCount)
{
    Q_ASSERT(address < UNIVERSE_SIZE);

    //qDebug() << "Write relative channel" << address << "value" << value;

    if (address + channelCount >= m_usedChannels)
        m_usedChannels = address + channelCount;

    // DMX Total Control: relative to what the faders below send now (or the
    // rest value): never to its own value of the previous tick
    if (channelCount == 1)
    {
        // DMX Total Control: a protected special effect only from a fader
        // that may fire it
        if (writeDenied(address))
            return false;

        short newVal = valueBelow(address);
        newVal += short(value) - RELATIVE_ZERO_8BIT;
        (*m_preGMValues)[address] = char(CLAMP(newVal, 0, UCHAR_MAX));
        (*m_blackoutValues)[address] = char(CLAMP(newVal, 0, UCHAR_MAX));
        (*m_writtenChannels)[address] = 1;
        updatePostGMValue(address);
    }
    else
    {
        quint32 currentValue = 0;
        for (int i = 0; i < channelCount; i++)
            currentValue = (currentValue << 8) + valueBelow(address + i);

        currentValue = qint32(CLAMP((qint32)currentValue + (qint32)value - RELATIVE_ZERO_16BIT, 0, 0xFFFF));

        for (int i = 0; i < channelCount; i++)
        {
            // DMX Total Control: (as above)
            if (writeDenied(address + i))
                continue;
            (*m_preGMValues)[address + i] = ((uchar *)&currentValue)[channelCount - 1 - i];
            (*m_blackoutValues)[address + i] = ((uchar *)&currentValue)[channelCount - 1 - i];
            (*m_writtenChannels)[address + i] = 1;
            updatePostGMValue(address + i);
        }
    }

    return true;
}

bool Universe::writeBlended(int address, quint32 value, int channelCount, Universe::BlendMode blend)
{
    // DMX Total Control: a protected special effect only from a fader that
    // may fire it (a pair whose first byte is protected is skipped whole;
    // writeMultiple filters the others)
    if (writeDenied(address))
        return false;

    if (address + channelCount >= m_usedChannels)
        m_usedChannels = address + channelCount;

    quint32 currentValue = 0;
    for (int i = 0; i < channelCount; i++)
        currentValue = (currentValue << 8) + uchar(m_preGMValues->at(address + i));

    switch (blend)
    {
        case NormalBlend:
        {
            if ((m_channelsMask->at(address) & HTP) && htpWins(address, value, currentValue) == false)
            {
                return false;
            }
        }
        break;
        case MaskBlend:
        {
            const float maxValue = (channelCount == 1)
                                   ? 255.0f
                                   : (channelCount == 2 ? 65535.0f : float(pow(255.0f, channelCount)));
            if (value)
            {
                if (currentValue)
                    value = float(currentValue) * (float(value) / maxValue);
                else
                    value = 0;
            }
        }
        break;
        case AdditiveBlend:
        {
            const float maxValue = (channelCount == 1)
                                   ? 255.0f
                                   : (channelCount == 2 ? 65535.0f : float(pow(255.0f, channelCount)));
            //qDebug() << "Universe write additive channel" << channel << ", value:" << currVal << "+" << value;
            value = fmin(float(currentValue + value), maxValue);
        }
        break;
        case SubtractiveBlend:
        {
            if (value >= currentValue)
                value = 0;
            else
                value = currentValue - value;
        }
        break;
        default:
            qDebug() << "[Universe] Blend mode not handled. Implement me!" << blend;
            return false;
        break;
    }

    writeMultiple(address, value, channelCount);

    return true;
}

/*********************************************************************
 * Load & Save
 *********************************************************************/

bool Universe::loadXML(QXmlStreamReader &root, int index, InputOutputMap *ioMap)
{
    if (root.name() != KXMLQLCUniverse)
    {
        qWarning() << Q_FUNC_INFO << "Universe node not found";
        return false;
    }

    int outputIndex = 0;

    QXmlStreamAttributes attrs = root.attributes();

    if (attrs.hasAttribute(KXMLQLCUniverseName))
        setName(attrs.value(KXMLQLCUniverseName).toString());

    if (attrs.hasAttribute(KXMLQLCUniversePassthrough))
    {
        if (attrs.value(KXMLQLCUniversePassthrough).toString() == KXMLQLCTrue ||
            attrs.value(KXMLQLCUniversePassthrough).toString() == "1")
            setPassthrough(true);
        else
            setPassthrough(false);
    }
    else
    {
        setPassthrough(false);
    }

    while (root.readNextStartElement())
    {
        QXmlStreamAttributes pAttrs = root.attributes();

        if (root.name() == KXMLQLCUniverseInputPatch)
        {
            QString plugin = KInputNone;
            quint32 inputLine = QLCIOPlugin::invalidLine();
            QString inputUID;
            QString inputName;
            QString profile = KInputNone;

            if (pAttrs.hasAttribute(KXMLQLCUniversePlugin))
                plugin = pAttrs.value(KXMLQLCUniversePlugin).toString();
            if (pAttrs.hasAttribute(KXMLQLCUniverseLineUID))
                inputUID = pAttrs.value(KXMLQLCUniverseLineUID).toString();
            if (pAttrs.hasAttribute(KXMLQLCUniverseLineName))
                inputName = pAttrs.value(KXMLQLCUniverseLineName).toString();
            else if (pAttrs.hasAttribute(KXMLQLCUniverseLineUID))
                inputName = inputUID; // backward compat: old files stored name in UID attribute
            if (pAttrs.hasAttribute(KXMLQLCUniverseLine))
                inputLine = pAttrs.value(KXMLQLCUniverseLine).toString().toUInt();
            if (pAttrs.hasAttribute(KXMLQLCUniverseProfileName))
                profile = pAttrs.value(KXMLQLCUniverseProfileName).toString();

            // apply the parameters just loaded
            ioMap->setInputPatch(index, plugin, inputUID, inputName, inputLine, profile);

            QXmlStreamReader::TokenType tType = root.readNext();
            if (tType == QXmlStreamReader::Characters)
                tType = root.readNext();

            // check if there is a PluginParameters tag defined
            if (tType == QXmlStreamReader::StartElement)
            {
                if (root.name() == KXMLQLCUniversePluginParameters)
                    loadXMLPluginParameters(root, InputPatchTag, 0);
                root.skipCurrentElement();
            }
        }
        else if (root.name() == KXMLQLCUniverseOutputPatch)
        {
            QString plugin = KOutputNone;
            QString outputUID;
            QString outputName;
            quint32 outputLine = QLCIOPlugin::invalidLine();

            if (pAttrs.hasAttribute(KXMLQLCUniversePlugin))
                plugin = pAttrs.value(KXMLQLCUniversePlugin).toString();
            if (pAttrs.hasAttribute(KXMLQLCUniverseLineUID))
                outputUID = pAttrs.value(KXMLQLCUniverseLineUID).toString();
            if (pAttrs.hasAttribute(KXMLQLCUniverseLineName))
                outputName = pAttrs.value(KXMLQLCUniverseLineName).toString();
            else if (pAttrs.hasAttribute(KXMLQLCUniverseLineUID))
                outputName = outputUID; // backward compat: old files stored name in UID attribute
            if (pAttrs.hasAttribute(KXMLQLCUniverseLine))
                outputLine = pAttrs.value(KXMLQLCUniverseLine).toString().toUInt();

            // apply the parameters just loaded
            ioMap->setOutputPatch(index, plugin, outputUID, outputName, outputLine, false, outputIndex);

            QXmlStreamReader::TokenType tType = root.readNext();
            if (tType == QXmlStreamReader::Characters)
                tType = root.readNext();

            // check if there is a PluginParameters tag defined
            if (tType == QXmlStreamReader::StartElement)
            {
                if (root.name() == KXMLQLCUniversePluginParameters)
                    loadXMLPluginParameters(root, OutputPatchTag, outputIndex);
                root.skipCurrentElement();
            }

            outputIndex++;
        }
        else if (root.name() == KXMLQLCUniverseFeedbackPatch)
        {
            QString plugin = KOutputNone;
            QString outputUID;
            QString outputName;
            quint32 output = QLCIOPlugin::invalidLine();

            if (pAttrs.hasAttribute(KXMLQLCUniversePlugin))
                plugin = pAttrs.value(KXMLQLCUniversePlugin).toString();
            if (pAttrs.hasAttribute(KXMLQLCUniverseLineUID))
                outputUID = pAttrs.value(KXMLQLCUniverseLineUID).toString();
            if (pAttrs.hasAttribute(KXMLQLCUniverseLineName))
                outputName = pAttrs.value(KXMLQLCUniverseLineName).toString();
            else if (pAttrs.hasAttribute(KXMLQLCUniverseLineUID))
                outputName = outputUID; // backward compat: old files stored name in UID attribute
            if (pAttrs.hasAttribute(KXMLQLCUniverseLine))
                output = pAttrs.value(KXMLQLCUniverseLine).toString().toUInt();

            // apply the parameters just loaded
            ioMap->setOutputPatch(index, plugin, outputUID, outputName, output, true);

            QXmlStreamReader::TokenType tType = root.readNext();
            if (tType == QXmlStreamReader::Characters)
                tType = root.readNext();

            // check if there is a PluginParameters tag defined
            if (tType == QXmlStreamReader::StartElement)
            {
                if (root.name() == KXMLQLCUniversePluginParameters)
                    loadXMLPluginParameters(root, FeedbackPatchTag, 0);
                root.skipCurrentElement();
            }
        }
        else
        {
            qWarning() << Q_FUNC_INFO << "Unknown Universe tag:" << root.name();
            root.skipCurrentElement();
        }
    }

    return true;
}

bool Universe::loadXMLPluginParameters(QXmlStreamReader &root, PatchTagType currentTag, int patchIndex)
{
    if (root.name() != KXMLQLCUniversePluginParameters)
    {
        qWarning() << Q_FUNC_INFO << "PluginParameters node not found";
        return false;
    }

    QXmlStreamAttributes pluginAttrs = root.attributes();
    // DMX Total Control: a patch asked for and not made keeps them, to save
    // them as the show had them (setRequestedPatch())
    RequestedPatch *asked = requested(currentTag == InputPatchTag ? RequestedPatch::Input
                                      : currentTag == FeedbackPatchTag ? RequestedPatch::Feedback
                                                                       : RequestedPatch::Output,
                                      currentTag == OutputPatchTag ? patchIndex : 0);
    for (int i = 0; i < pluginAttrs.count(); i++)
    {
        QXmlStreamAttribute attr = pluginAttrs.at(i);
        if (asked != NULL)
            asked->parameters.insert(attr.name().toString(), attr.value().toString());
        if (currentTag == InputPatchTag)
        {
            InputPatch *ip = inputPatch();
            if (ip != NULL)
                ip->setPluginParameter(attr.name().toString(), attr.value().toString());
        }
        else if (currentTag == OutputPatchTag)
        {
            // (DMX Total Control: by its place in the show: one before it
            // whose plugin is missing has no patch)
            OutputPatch *op = fallbackOutputPatch(patchIndex);
            if (op != NULL)
                op->setPluginParameter(attr.name().toString(), attr.value().toString());
        }
        else if (currentTag == FeedbackPatchTag)
        {
            OutputPatch *fbp = feedbackPatch();
            if (fbp != NULL)
                fbp->setPluginParameter(attr.name().toString(), attr.value().toString());
        }
    }
    root.skipCurrentElement();

    return true;
}

bool Universe::saveXML(QXmlStreamWriter *doc) const
{
    Q_ASSERT(doc != NULL);

    doc->writeStartElement(KXMLQLCUniverse);
    doc->writeAttribute(KXMLQLCUniverseName, name());
    doc->writeAttribute(KXMLQLCUniverseID, QString::number(id()));

    if (passthrough() == true)
        doc->writeAttribute(KXMLQLCUniversePassthrough, KXMLQLCTrue);

    // DMX Total Control: a patch the show asked for and didn't get is saved
    // as the show had it, in its place (not the line it fell back on): the
    // show keeps its output for the computer that has it
    QList<RequestedPatch> asked = m_requested;
    auto takeAsked = [&asked](int role, int index, RequestedPatch *patch) {
        for (int i = 0; i < asked.size(); i++)
        {
            if (asked.at(i).role == role && asked.at(i).index == index)
            {
                *patch = asked.takeAt(i);
                return true;
            }
        }
        return false;
    };
    auto saveAsked = [this, doc](const QString &tag, const RequestedPatch &patch) {
        savePatchXML(doc, tag, patch.plugin, patch.name, patch.uid, patch.line, patch.profile, patch.parameters);
    };
    RequestedPatch patch;

    if (takeAsked(RequestedPatch::Input, 0, &patch))
        saveAsked(KXMLQLCUniverseInputPatch, patch);
    else if (inputPatch() != NULL)
    {
        savePatchXML(doc, KXMLQLCUniverseInputPatch, inputPatch()->pluginName(),
            inputPatch()->inputName(), inputPatch()->inputUID(),
            inputPatch()->input(), inputPatch()->profileName(), inputPatch()->getPluginParameters());
    }
    // (in the order of the show: a request whose plugin is missing has no
    // patch; one that fell back has the patch it fell back on)
    int live = 0;
    for (int index = 0; live < m_outputPatchList.count() || asked.isEmpty() == false; index++)
    {
        if (takeAsked(RequestedPatch::Output, index, &patch))
        {
            saveAsked(KXMLQLCUniverseOutputPatch, patch);
            if (patch.pluginMissing == false)
                live++;
            continue;
        }
        if (live >= m_outputPatchList.count())
        {
            // (the requests left: a feedback one, or past the outputs)
            bool more = false;
            for (const RequestedPatch &other : std::as_const(asked))
                more = more || (other.role == RequestedPatch::Output && other.index > index);
            if (more)
                continue;
            break;
        }
        OutputPatch *op = m_outputPatchList.at(live++);
        savePatchXML(doc, KXMLQLCUniverseOutputPatch, op->pluginName(),
            op->outputName(), op->outputUID(),
            op->output(), "", op->getPluginParameters());
    }
    if (takeAsked(RequestedPatch::Feedback, 0, &patch))
        saveAsked(KXMLQLCUniverseFeedbackPatch, patch);
    else if (feedbackPatch() != NULL)
    {
        savePatchXML(doc, KXMLQLCUniverseFeedbackPatch, feedbackPatch()->pluginName(),
            feedbackPatch()->outputName(), feedbackPatch()->outputUID(),
            feedbackPatch()->output(), "", feedbackPatch()->getPluginParameters());
    }

    /* End the <Universe> tag */
    doc->writeEndElement();

    return true;
}

void Universe::savePatchXML(
    QXmlStreamWriter *doc,
    const QString &tag,
    const QString &pluginName,
    const QString &lineName,
    const QString &lineUID,
    quint32 line,
    QString profileName,
    QMap<QString, QVariant> parameters) const
{
    // sanity check: don't save invalid data
    if (pluginName.isEmpty() || pluginName == KInputNone || line == QLCIOPlugin::invalidLine())
        return;

    doc->writeStartElement(tag);
    doc->writeAttribute(KXMLQLCUniversePlugin, pluginName);
    doc->writeAttribute(KXMLQLCUniverseLineName, lineName);
    doc->writeAttribute(KXMLQLCUniverseLineUID, lineUID);
    doc->writeAttribute(KXMLQLCUniverseLine, QString::number(line));
    if (!profileName.isEmpty() && profileName != KInputNone)
        doc->writeAttribute(KXMLQLCUniverseProfileName, profileName);

    savePluginParametersXML(doc, parameters);
    doc->writeEndElement();
}

bool Universe::savePluginParametersXML(QXmlStreamWriter *doc,
                                       QMap<QString, QVariant> parameters) const
{
    Q_ASSERT(doc != NULL);

    if (parameters.isEmpty())
        return false;

    doc->writeStartElement(KXMLQLCUniversePluginParameters);
    QMapIterator<QString, QVariant> it(parameters);
    while (it.hasNext())
    {
        it.next();
        QString pName = it.key();
        QVariant pValue = it.value();
        doc->writeAttribute(pName, pValue.toString());
    }
    doc->writeEndElement();

    return true;
}

/*****************************************************************************
 * Offline rendering (DMX Total Control)
 *****************************************************************************/

void Universe::renderFrame(uint elapsedMs)
{
    processFaders(elapsedMs);
}

/*****************************************************************************
 * Live mixer (DMX Total Control)
 *****************************************************************************/

void Universe::setMixerLayer(const QSharedPointer<const MixerLayer> &layer)
{
    QMutexLocker mixerLocker(&m_mixerMutex);
    if (m_mixerClock.isValid() == false)
        m_mixerClock.start();
    m_mixerLayer = layer;
}

void Universe::setInputLayer(const QSharedPointer<const InputLayer> &layer)
{
    QMutexLocker mixerLocker(&m_mixerMutex);
    m_inputLayer = layer;
}

void Universe::giveInputBack()
{
    for (int ch : std::as_const(m_inputWrote))
    {
        (*m_preGMValues)[ch] = m_restValues->at(ch);
        (*m_blackoutValues)[ch] = m_restValues->at(ch);
        updatePostGMValue(ch);
    }
    m_inputWrote.clear();
}

void Universe::applyInputLayer(uint elapsedMs)
{
    QSharedPointer<const InputLayer> layer;
    {
        QMutexLocker mixerLocker(&m_mixerMutex);
        layer = m_inputLayer;
    }
    if (layer.isNull())
    {
        m_inputLevel = 0.0;
        return;
    }
    const double step = layer->fadeMs > 0 ? double(elapsedMs) / layer->fadeMs : 1.0;
    m_inputLevel = layer->on ? qMin(1.0, m_inputLevel + step) : qMax(0.0, m_inputLevel - step);
    if (m_inputLevel <= 0.0)
        return;

    const bool highest = layer->rules.isEmpty();
    for (int ch = 0; ch < UNIVERSE_SIZE && ch < layer->values.size(); ch++)
    {
        if ((highest == false && layer->rules.at(ch) == 0) || (m_frameRoles != nullptr && m_frameRoles[ch] != 0))
            continue;
        const int in = uchar(layer->values.at(ch));
        const int below = uchar(m_preGMValues->at(ch));
        const int value = highest ? qMax(below, qRound(in * m_inputLevel)) : below + qRound((in - below) * m_inputLevel);
        if (value == below)
            continue;
        (*m_preGMValues)[ch] = char(value);
        if ((m_channelsMask->at(ch) & HTP) == 0)
        {
            m_inputWrote.append(ch);
            // (in Blackout a head stays where it is; a channel of no fixture
            // may be light: dark)
            if (m_restMask->at(ch))
                (*m_blackoutValues)[ch] = char(value);
        }
        if (ch >= m_usedChannels)
            m_usedChannels = ch + 1;
        if (ch >= m_totalChannels)
        {
            m_totalChannels = ch + 1;
            m_totalChannelsChanged = true;
        }
        updatePostGMValue(ch);
    }
}

void Universe::applyMixerLayer(const MixerLayer &layer)
{
    const qint64 now = m_mixerClock.isValid() ? m_mixerClock.elapsed() : 0;

    auto get = [this](int address) -> int
    {
        return address >= 0 && address < UNIVERSE_SIZE ? uchar(m_preGMValues->at(address)) : 0;
    };
    auto put = [this](int address, int value)
    {
        if (address < 0 || address >= UNIVERSE_SIZE)
            return;
        // DMX Total Control: never on a protected special effect
        if (m_frameRoles != nullptr && m_frameRoles[address] != 0)
            return;
        (*m_preGMValues)[address] = char(qBound(0, value, 255));
        if (address >= m_usedChannels)
            m_usedChannels = address + 1;
        updatePostGMValue(address);
    };
    // the light of a head, from its colour channels
    auto brightness = [&](const MixerUnit::Head &h) -> int
    {
        int v = qMax(qMax(get(h.r), get(h.g)), qMax(get(h.b), get(h.w)));
        if (h.c >= 0 || h.m >= 0 || h.y >= 0)
            v = qMax(v, 255 - qMin(qMin(h.c >= 0 ? get(h.c) : 255, h.m >= 0 ? get(h.m) : 255),
                                   h.y >= 0 ? get(h.y) : 255));
        return v;
    };
    auto scaleHead = [&](const MixerUnit::Head &h, qreal f)
    {
        for (int a : { h.r, h.g, h.b, h.w })
            if (a >= 0)
                put(a, qRound(get(a) * f));
        for (int a : { h.c, h.m, h.y })
            if (a >= 0)
                put(a, 255 - qRound((255 - get(a)) * f));
    };

    for (const MixerUnit &unit : layer)
    {
        const bool hasDimmer = unit.dimmers.isEmpty() == false;

        // 1. colour: the hue of the mixer, or white for a flash, keeping the light of the scene
        if (unit.colour || unit.flash)
        {
            for (const MixerUnit::Head &h : unit.heads)
            {
                int v = brightness(h);
                if (v == 0 && (hasDimmer || unit.flash || unit.full))
                    v = 255;
                QColor c = unit.flash ? QColor(v, v, v)
                                      : QColor::fromHsvF(float(unit.hue), float(unit.saturation), float(v) / 255.0f);
                put(h.r, c.red());
                put(h.g, c.green());
                put(h.b, c.blue());
                put(h.w, unit.flash ? v : qRound((1.0 - unit.saturation) * v));
                put(h.c, 255 - c.red());
                put(h.m, 255 - c.green());
                put(h.y, 255 - c.blue());
            }
        }

        // 2. light: blackout, full (or flash), or the mixer dimmer; then the strobe
        const bool off = unit.strobeHz > 0.0 && std::fmod(double(now) * unit.strobeHz / 1000.0, 1.0) >= 0.5;
        if (hasDimmer)
        {
            for (int d : unit.dimmers)
            {
                int value = unit.blackout ? 0 : (unit.full || unit.flash) ? 255 : qRound(get(d) * unit.dimmer);
                put(d, off ? 0 : value);
            }
        }
        else
        {
            for (const MixerUnit::Head &h : unit.heads)
            {
                qreal f = unit.dimmer;
                if (unit.blackout)
                {
                    f = 0.0;
                }
                else if (unit.full || unit.flash)
                {
                    int v = brightness(h);
                    if (v == 0)
                    {
                        // nothing lit: full is white
                        for (int a : { h.r, h.g, h.b, h.w })
                            put(a, 255);
                        for (int a : { h.c, h.m, h.y })
                            put(a, 0);
                        v = 255;
                    }
                    f = 255.0 / v;
                }
                scaleHead(h, off ? 0.0 : f);
            }
        }
    }
}
