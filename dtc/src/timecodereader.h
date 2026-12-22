/*
  DMX Total Control
  timecodereader.h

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

#ifndef TIMECODEREADER_H
#define TIMECODEREADER_H

#include <QObject>
#include <QString>
#include <QMutex>
#include <atomic>

#include "ltcdecoder.h"

class DriveControl;
class Doc;

/**
 * The timecode that comes in from outside: of the MIDI inputs that are on
 * (MTC), of the Art-Net ones and, with ltc on, of the audio input (LTC). The
 * plugins send each time on input channel 532, with the key "mtc:<ms>:<fps>"
 * or "arttc:<h>:<m>:<s>:<f>:<fps>". It goes to the MasterTimer, where the
 * Timecode cuelists that follow one read it. When two come at once, the first
 * one counts until it stops. QML asks status() about ten times a second.
 *
 * The frame rates are 24, 25, 29 (29.97 drop-frame) and 30.
 */
class TimecodeReader : public QObject
{
    Q_OBJECT

    /** Listens for an LTC timecode on the audio input (of this computer) */
    Q_PROPERTY(bool ltc READ ltc WRITE setLtc NOTIFY ltcChanged)

public:
    /** The input channel of the timecodes (CHANNEL_OFFSET_MTC) */
    static const quint32 kChannel = 532;

    explicit TimecodeReader(Doc *doc, QObject *parent = nullptr);

    /** The audio input the LTC comes from */
    void listenTo(DriveControl *drive);
    bool ltc() const;
    void setLtc(bool on);

    /** "MTC 01:00:12:05 · 25 fps", "LTC …" or "Art-Net …", or "No timecode"
     *  when none came in the last 250 ms */
    Q_INVOKABLE QString status() const;
    /** A timecode came in the last 250 ms */
    Q_INVOKABLE bool receiving() const;
    /** The frame rate of the last timecode that came, else 25 */
    Q_INVOKABLE int frameRate() const;

    /** An offset as hh:mm:ss:ff, in frames of the last timecode that came
     *  (25 fps until one comes) */
    Q_INVOKABLE QString offsetText(int ms) const;
    /** hh:mm:ss:ff (or hh, hh:mm, hh:mm:ss; ':', ';' or '.' between them)
     *  as ms, in frames of the last timecode; -1 when it is not a time */
    Q_INVOKABLE int parseOffset(const QString &text) const;

    /** hh:mm:ss:ff of $ms at $fps */
    static QString timecodeText(qint64 ms, int fps);
    /** The ms of hh:mm:ss:ff at $fps; -1 when it is not a time at that rate */
    static qint64 timecodeMs(int hours, int minutes, int seconds, int frames, int fps);

signals:
    void ltcChanged();

private slots:
    void slotInputValueChanged(quint32 universe, quint32 channel, uchar value, const QString &key);
    /** A piece of the audio input, in its thread */
    void hear(const short *samples, int count, int sampleRate);

private:
    enum Source { Mtc, ArtNet, Ltc };
    /** A time that came, in any thread */
    void take(Source source, qint64 ms, int fps);

private:
    Doc *m_doc;
    DriveControl *m_drive = nullptr;
    bool m_ltc;
    /** (0: none came) */
    std::atomic<int> m_fps;
    /** The one that counts, chosen one at a time */
    QMutex m_taking;
    std::atomic<int> m_source { Mtc };
    /** only of the audio thread */
    LtcDecoder m_decoder;
};

#endif
