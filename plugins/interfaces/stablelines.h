/*
  DMX Total Control
  stablelines.h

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

#ifndef STABLELINES_H
#define STABLELINES_H

#include <QList>

#include <algorithm>

/**
 * DMX Total Control: the lines of a network plugin (Art-Net, E1.31, OSC:
 * one per IPv4 address of this computer) keep their numbers for the whole
 * session. The plugins read the addresses again each time their lines are
 * listed; they used to sort the whole list again each time, so an address
 * that came later (a cable into a node gives a 169.254 address, a VPN, a
 * virtual adapter) and sorted before an open one took its number, and the
 * patch, which keeps its number, sent its universe to the wrong address or
 * nowhere.
 *
 * $found (the addresses read now, in the order read) goes into $lines:
 *  - the first time ($lines empty), every entry not $same as one already
 *    taken, sorted by $key: the order of the plugin, as before;
 *  - after that, only the entries whose $key isn't there yet, at the end;
 *    nothing is moved, and an address that went stays (it is not renumbered
 *    either: the NetworkWatcher of the program tells it is gone).
 *
 * @return true the first time (the plugin sets its properties then)
 */
template <typename T, typename KeyFn, typename SameFn>
bool appendStableLines(QList<T> &lines, const QList<T> &found, KeyFn key, SameFn same)
{
    const bool first = lines.isEmpty();
    for (const T &entry : found)
    {
        bool there = false;
        for (const T &line : std::as_const(lines))
        {
            if (same(line, entry) || (first == false && key(line) == key(entry)))
            {
                there = true;
                break;
            }
        }
        if (there == false)
            lines.append(entry);
    }
    if (first)
        std::sort(lines.begin(), lines.end(),
                  [&key](const T &a, const T &b) { return key(a) < key(b); });
    return first;
}

/** The property a network plugin sets on itself: its lines never change
 *  their number, and a patch never needs to close its line to find it
 *  again (KPluginKeepsOpenLines of the engine, outputpatch.h) */
#define KStableLinesKeepsOpenLines "keepsOpenLines"

#endif
