/*
  DMX Total Control
  ltcdecoder.cpp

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

#include "ltcdecoder.h"
#include "timecodereader.h"

namespace
{

// quieter than this (of 32768) is noise
const double kQuiet = 150.0;
// how long the tops and the bottoms last: some 20 ms
const double kForget = 1000.0;
// the bits of a second: 1920 at 24 fps to 2400 at 30
const double kMiddleBits = 2160.0;
const double kFewestBits = 1600.0;
const double kMostBits = 2700.0;
// bits 64 to 79 of each frame, the first one lowest
const quint16 kSyncWord = 0xBFFC;

}

bool LtcDecoder::feed(const short *samples, int count, int rate)
{
    if (rate <= 0)
        return false;
    if (rate != m_rate)
    {
        *this = LtcDecoder();
        m_rate = rate;
        m_cell = rate / kMiddleBits;
    }

    int age = -1;
    for (int i = 0; i < count; i++)
    {
        const double x = samples[i];
        const double fall = (m_top - m_bottom) / kForget;
        m_top = qMax(x, m_top - fall);
        m_bottom = qMin(x, m_bottom + fall);
        m_since++;
        m_samples++;

        const double middle = (m_top + m_bottom) / 2.0;
        const double margin = qMax(kQuiet, (m_top - m_bottom) / 8.0);
        if (m_high ? x > middle - margin : x < middle + margin)
            continue;
        m_high = !m_high;
        if (edge(m_since))
        {
            age = count - 1 - i;
            m_ms = m_last;
            m_fps = m_lastFps;
        }
        m_since = 0;
    }
    if (age < 0)
        return false;
    // (its label is where the frame started, and it has just ended)
    m_ms += qRound64(1000.0 / (m_fps == 29 ? 30.0 / 1.001 : m_fps) + 1000.0 * age / m_rate);
    return true;
}

bool LtcDecoder::edge(int samples)
{
    if (samples > m_cell * 1.5 || samples < m_cell * 0.3)
    {
        // not a timecode, or a piece of it is missing
        m_half = 0;
        m_bits = 0;
        return false;
    }
    const bool whole = samples > m_cell * 0.75;
    if (whole == false && m_half == 0)
    {
        m_half = samples;
        return false;
    }
    // (a whole one after half a 1: it was reading the halves the wrong way round)
    if (whole && m_half > 0)
        m_bits = 0;
    const int length = whole ? samples : m_half + samples;
    m_half = 0;
    m_cell = qBound(m_rate / kMostBits, m_cell + (length - m_cell) / 8.0, m_rate / kFewestBits);
    return push(whole ? 0 : 1);
}

bool LtcDecoder::push(int bit)
{
    m_data = (m_data >> 1) | (quint64(m_sync & 1) << 63);
    m_sync = quint16((m_sync >> 1) | (bit << 15));
    m_bits++;
    if (m_sync != kSyncWord)
        return false;

    const bool full = m_bits == 80;
    const double speed = m_samples > 0 ? double(m_rate) / m_samples : 0.0;
    m_bits = 0;
    m_samples = 0;
    if (full == false)
        return false;

    const auto number = [this](int units, int tens, int tensBits) {
        return int(m_data >> units & 15) + 10 * int(m_data >> tens & ((1 << tensBits) - 1));
    };
    m_lastFps = (m_data >> 10 & 1) ? 29 : speed < 24.5 ? 24 : speed < 27.5 ? 25 : 30;
    const qint64 ms = TimecodeReader::timecodeMs(number(48, 56, 2), number(32, 40, 3), number(16, 24, 3), number(0, 8, 2), m_lastFps);
    const qint64 step = ms - m_last;
    const bool next = ms >= 0 && m_last >= 0 && step > 0 && step * m_lastFps < 1500;
    m_last = ms;
    return next;
}
