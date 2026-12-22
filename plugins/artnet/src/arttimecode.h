/*
  DMX Total Control
  arttimecode.h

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

#ifndef ARTTIMECODE_H
#define ARTTIMECODE_H

#include <QByteArray>
#include <QString>

/** The input channel of the timecodes, as the MIDI plugin has it (CHANNEL_OFFSET_MTC) */
#define ARTNET_TIMECODE_CHANNEL 532

/** The time of an ArtTimeCode packet as the key of an input,
 *  "arttc:<h>:<m>:<s>:<f>:<fps>" (29: 29.97 drop-frame); empty when it isn't one */
inline QString artTimecodeKey(const QByteArray &data)
{
    // 13 the stream (0: the main one, the others are left out), 14 frames, 15 seconds, 16 minutes, 17 hours, 18 film, EBU, drop-frame or SMPTE
    static const int fps[4] = { 24, 25, 29, 30 };
    if (data.size() < 19 || data.at(13) != 0 || uchar(data.at(18)) > 3)
        return QString();
    return QString("arttc:%1:%2:%3:%4:%5").arg(uchar(data.at(17))).arg(uchar(data.at(16)))
        .arg(uchar(data.at(15))).arg(uchar(data.at(14))).arg(fps[uchar(data.at(18))]);
}

#endif
