/*
  DMX Total Control
  musiclevels.cpp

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

#include <QSettings>
#include <QTimer>

#include <algorithm>
#include <cmath>

#include "drivecontrol.h"
#include "musiclevels.h"

#define KSettingOn QStringLiteral("music/on")
// the audio input comes in pieces of 2048 samples (audiocapture.h)
#define KPieceMs 46.0
// without a piece for this long, the input gives nothing
#define KDeafMs 500
// the loudest lately: forgotten by half in this time
#define KPeakHalfMs 20000.0

namespace
{

struct Kind
{
    const char *key;
    // its part of the 16 bands of the audio input (40 Hz to 5 kHz and up)
    int first;
    int last;
    // the loudest it takes for full: below it is noise
    double quiet;
};
const Kind KKinds[MusicLevels::BandCount] = { { "bass", 0, 4, 0.2 }, { "mids", 5, 11, 0.1 },
                                              { "treble", 12, 15, 0.05 }, { "volume", 0, 15, 0.1 } };

struct Setting
{
    const char *key;
    int from;
    int to;
    int normal;
};
const Setting KGain = { "gain", 25, 400, 100 };
const Setting KThreshold = { "threshold", 5, 100, 60 };
const Setting KFall = { "fall", 50, 2000, 300 };

QString settingKey(int band, const char *key)
{
    return QStringLiteral("music/%1/%2").arg(QLatin1String(KKinds[band].key), QLatin1String(key));
}

int readSetting(int band, const Setting &setting)
{
    return qBound(setting.from, QSettings().value(settingKey(band, setting.key), setting.normal).toInt(), setting.to);
}

}

MusicLevels::MusicLevels(DriveControl *drive, QObject *parent)
    : QObject(parent)
    , m_drive(drive)
    , m_on(QSettings().value(KSettingOn, true).toBool())
    , m_watched(false)
    , m_mapped(false)
    , m_deaf(new QTimer(this))
    , m_pending(0)
    , m_restart(0)
{
    m_deaf->setSingleShot(true);
    m_deaf->setInterval(KDeafMs);
    connect(m_deaf, &QTimer::timeout, this, [this]() {
        // (a piece on its way: heard after all)
        if (m_pending.loadRelaxed() == 0)
            silence();
    });
    for (int b = 0; b < BandCount; b++)
    {
        m_gain[b].storeRelaxed(readSetting(b, KGain));
        m_threshold[b].storeRelaxed(readSetting(b, KThreshold));
        m_fall[b].storeRelaxed(readSetting(b, KFall));
        m_levels[b] = 0.0;
        m_over[b] = false;
        m_peak[b] = m_now[b] = 0.0;
    }
    connect(m_drive, &DriveControl::audioBands, this, &MusicLevels::hear, Qt::DirectConnection);
}

bool MusicLevels::isOn() const
{
    return m_on;
}

void MusicLevels::setOn(bool on)
{
    if (on == m_on)
        return;
    m_on = on;
    QSettings().setValue(KSettingOn, on);
    emit bandsChanged();
    settleWanted();
    settle();
}

QString MusicLevels::name(int band)
{
    switch (band)
    {
        case Bass: return tr("Bass");
        case Mids: return tr("Mids");
        case Treble: return tr("Treble");
        case Volume: return tr("Volume");
        default: return QString();
    }
}

QVariantList MusicLevels::bands() const
{
    QVariantList list;
    for (int b = 0; b < BandCount; b++)
        list.append(QVariantMap({ { "name", name(b) }, { "gain", m_gain[b].loadRelaxed() },
                                  { "threshold", m_threshold[b].loadRelaxed() }, { "fall", m_fall[b].loadRelaxed() } }));
    return list;
}

void MusicLevels::setBand(int band, const QString &key, int value)
{
    if (band < 0 || band >= BandCount)
        return;
    const auto put = [&](const Setting &setting, QAtomicInt &to) {
        if (key != QLatin1String(setting.key))
            return;
        to.storeRelaxed(qBound(setting.from, value, setting.to));
        QSettings().setValue(settingKey(band, setting.key), to.loadRelaxed());
        emit bandsChanged();
    };
    put(KGain, m_gain[band]);
    put(KThreshold, m_threshold[band]);
    put(KFall, m_fall[band]);
}

QVariantList MusicLevels::levels() const
{
    return QVariantList(std::begin(m_levels), std::end(m_levels));
}

qreal MusicLevels::level(int band) const
{
    return band >= 0 && band < BandCount ? m_levels[band] : 0.0;
}

bool MusicLevels::isOver(int band) const
{
    return band >= 0 && band < BandCount && m_over[band];
}

bool MusicLevels::isWatched() const
{
    return m_watched;
}

void MusicLevels::setWatched(bool watched)
{
    if (watched == m_watched)
        return;
    m_watched = watched;
    emit watchedChanged();
    settleWanted();
}

bool MusicLevels::isMapped() const
{
    return m_mapped;
}

void MusicLevels::setMapped(bool mapped)
{
    if (mapped == m_mapped)
        return;
    m_mapped = mapped;
    emit mappedChanged();
    settleWanted();
}

void MusicLevels::settleWanted()
{
    const bool wanted = m_on && (m_mapped || m_watched);
    m_drive->setBandsWanted(wanted);
    if (wanted == false)
        silence();
}

void MusicLevels::silence()
{
    m_restart.storeRelaxed(1);
    for (int b = 0; b < BandCount; b++)
        m_heard[b].storeRelaxed(0);
    settle();
}

void MusicLevels::hear(const double *bands, int size)
{
    // (a matrix may ask for another number of them)
    if (size != 16)
        return;
    static const double forget = std::pow(0.5, KPieceMs / KPeakHalfMs);
    if (m_restart.testAndSetRelaxed(1, 0))
        std::fill(std::begin(m_now), std::end(m_now), 0.0);
    for (int b = 0; b < BandCount; b++)
    {
        const Kind &kind = KKinds[b];
        double sum = 0.0;
        for (int i = kind.first; i <= kind.last; i++)
            sum += bands[i];
        const double loud = sum / double(kind.last - kind.first + 1);
        m_peak[b] = std::max({ loud, m_peak[b] * forget, kind.quiet });
        const double level = qBound(0.0, loud / m_peak[b] * m_gain[b].loadRelaxed() / 100.0, 1.0);
        m_now[b] = qMax(level, m_now[b] * std::exp(-KPieceMs / m_fall[b].loadRelaxed()));
        m_heard[b].storeRelaxed(qRound(m_now[b] * 1000.0));
    }
    // (one at a time on its way: a busy window gets the last one)
    if (m_pending.testAndSetRelaxed(0, 1))
        QMetaObject::invokeMethod(this, "settle", Qt::QueuedConnection);
}

void MusicLevels::settle()
{
    m_pending.storeRelaxed(0);
    bool changed = false;
    for (int b = 0; b < BandCount; b++)
    {
        const qreal level = m_on ? m_heard[b].loadRelaxed() / 1000.0 : 0.0;
        const qreal threshold = m_threshold[b].loadRelaxed() / 100.0;
        const bool over = level >= (m_over[b] ? threshold * 0.8 : threshold);
        changed = changed || level != m_levels[b] || over != m_over[b];
        m_levels[b] = level;
        m_over[b] = over;
    }
    if (std::any_of(std::begin(m_levels), std::end(m_levels), [](qreal level) { return level > 0.0; }))
        m_deaf->start();
    else
        m_deaf->stop();
    if (changed)
        emit moved();
}
