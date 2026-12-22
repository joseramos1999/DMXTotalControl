/*
  DMX Total Control
  ltcdecoder.h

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

#ifndef LTCDECODER_H
#define LTCDECODER_H

#include <QtGlobal>

/**
 * Reads an LTC timecode (SMPTE 12M) out of mono audio, forwards and near its
 * normal speed. A frame is 80 bits; the level changes at the start of each
 * bit, and in the middle of a 1 too. A time counts once two frames in a row
 * agree, so music or noise are never taken for one.
 */
class LtcDecoder
{
public:
    /** The next $count samples, at $rate a second. True when they bring a time */
    bool feed(const short *samples, int count, int rate);

    /** The time at the end of the last samples that brought one, in ms */
    qint64 ms() const { return m_ms; }
    /** Its frame rate: 24, 25, 29 (29.97 drop-frame) or 30 */
    int fps() const { return m_fps; }

private:
    /** The level changed, $samples after the last time. True at the end of a frame */
    bool edge(int samples);
    bool push(int bit);

private:
    int m_rate = 0;
    // the level: its last tops and bottoms, and how long it has been there
    double m_top = 0;
    double m_bottom = 0;
    bool m_high = false;
    int m_since = 0;
    // how long a bit is, in samples, and the first half of a 1 (0: none)
    double m_cell = 0;
    int m_half = 0;
    // the last 80 bits: 64 of data and the 16 of the sync word
    quint64 m_data = 0;
    quint16 m_sync = 0;
    // since the last sync word
    int m_bits = 0;
    int m_samples = 0;
    // the start of the last frame read (-1: none) and its rate; ms() and
    // fps() are of the last one that agrees with the one before it
    qint64 m_last = -1;
    int m_lastFps = 25;
    qint64 m_ms = -1;
    int m_fps = 25;
};

#endif
