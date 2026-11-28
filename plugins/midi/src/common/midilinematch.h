/*
  DMX Total Control
  midilinematch.h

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

#ifndef MIDILINEMATCH_H
#define MIDILINEMATCH_H

#include <QStringList>
#include <QList>

/**
 * DMX Total Control: the pure rules of the MIDI ports that come, go and are
 * numbered anew while the program runs (no device, no platform): the MIDI
 * plugin's rescan and the MIDI plugin of the tests use the same ones.
 */
namespace MidiLineMatch
{
    /** For each port of $after (the names now, in their order): the index
     *  in $before of the same port, or -1 for a new one. The same port is
     *  the same name and the same one of the ports with that name (the
     *  first, the second...): two identical controllers keep their order.
     *  Each index of $before is given once at most */
    QList<int> match(const QStringList &before, const QStringList &after);

    /** What opening a port asks for, from its state */
    enum OpenAction
    {
        /** Closed: open it (for that universe) */
        Open,
        /** Open already for that universe (its line got another number, or
         *  it is asked again): nothing is opened again, and it is open */
        AlreadyOpen,
        /** Open for another universe: not for this one */
        Refuse
    };

    /** A port that is $open, for $openUniverse (UINT_MAX: none), asked to
     *  open for $universe */
    OpenAction openAction(bool open, quint32 openUniverse, quint32 universe);

    /** The device a device-interface path names, to compare two paths: in
     *  lower case, without the "\\?\" before it nor the class and reference
     *  after it ("#{6994ad04-...}\global"): every interface of one device
     *  (its MIDI ports, its audio ones, the message Windows sends when it
     *  goes) gives the same. Empty for an empty path */
    QString interfaceKey(const QString &path);
}

#endif
