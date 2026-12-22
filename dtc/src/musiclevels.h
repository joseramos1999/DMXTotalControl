/*
  DMX Total Control
  musiclevels.h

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

#ifndef MUSICLEVELS_H
#define MUSICLEVELS_H

#include <QVariantList>
#include <QAtomicInt>
#include <QObject>

class DriveControl;
class QTimer;

/**
 * The music of the audio input as controls for Mappings: its bass, mids,
 * treble and volume. Each one goes from 0 to 1 against the loudest it has
 * been lately, so the volume of the room doesn't matter; it rises at once and
 * falls in its time. Over its threshold it is a button held down. The audio
 * input is open only while a mapping follows the music or its meters are on
 * screen. Its settings are of this computer, not of the show.
 */
class MusicLevels : public QObject
{
    Q_OBJECT

    /** The music drives its mappings (off: silence for them) */
    Q_PROPERTY(bool on READ isOn WRITE setOn NOTIFY bandsChanged)
    /** { name, gain (%), threshold (%), fall (ms) } of each one */
    Q_PROPERTY(QVariantList bands READ bands NOTIFY bandsChanged)
    /** Where each one is now, 0..1 */
    Q_PROPERTY(QVariantList levels READ levels NOTIFY moved)
    /** Its meters are on screen */
    Q_PROPERTY(bool watched READ isWatched WRITE setWatched NOTIFY watchedChanged)
    /** Some mapping follows it */
    Q_PROPERTY(bool mapped READ isMapped NOTIFY mappedChanged)

public:
    enum Band { Bass, Mids, Treble, Volume, BandCount };

    explicit MusicLevels(DriveControl *drive, QObject *parent = nullptr);

    bool isOn() const;
    void setOn(bool on);

    QVariantList bands() const;
    static QString name(int band);
    /** Its $key, "gain", "threshold" or "fall", at $value */
    Q_INVOKABLE void setBand(int band, const QString &key, int value);

    QVariantList levels() const;
    qreal level(int band) const;
    /** Over its threshold (until it falls a fifth below it) */
    bool isOver(int band) const;

    bool isWatched() const;
    void setWatched(bool watched);

    bool isMapped() const;
    void setMapped(bool mapped);

public slots:
    /** The $size bands of a piece of the music, from the audio thread */
    void hear(const double *bands, int size);

signals:
    void bandsChanged();
    void moved();
    void watchedChanged();
    void mappedChanged();

private slots:
    /** The levels heard, here in the GUI thread */
    void settle();

private:
    void settleWanted();
    void silence();

private:
    DriveControl *m_drive;
    bool m_on;
    bool m_watched;
    bool m_mapped;
    qreal m_levels[BandCount];
    bool m_over[BandCount];
    // nothing heard for a while (the input was unplugged): silence
    QTimer *m_deaf;

    // shared with the audio thread
    QAtomicInt m_gain[BandCount];
    QAtomicInt m_threshold[BandCount];
    QAtomicInt m_fall[BandCount];
    QAtomicInt m_heard[BandCount];
    QAtomicInt m_pending;
    // it starts again from silence
    QAtomicInt m_restart;
    // only of the audio thread
    double m_peak[BandCount];
    double m_now[BandCount];
};

#endif
