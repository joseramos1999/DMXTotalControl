/*
  DMX Total Control
  dmxnames.js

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

// (Barra de pestañas · ola 5) The fixtures over the channels of a universe,
// for the DMX levels (setup/DmxMonitor.qml: Salidas › «Niveles DMX» and the
// page «Monitor»). Plain functions, nothing of Qt: the backend test runs them.
//
// $fixtures: the fixtures of the show (Core.patch.fixtures), each { id,
// name, universe (0-based), address (1-based), channels }.

/** The channels of a universe */
var channelCount = 512

/** $value as a plain array (a list of Core comes as a sequence); anything
 *  else, [] */
function listOf(value) {
    if (value === null || value === undefined || typeof value === "string" || typeof value.length !== "number")
        return []
    return Array.prototype.slice.call(value)
}

/** Who has each channel of $universe: 512 indexes into $fixtures, -1 for a
 *  channel of nobody (two fixtures over a channel: the last one). The
 *  channels past 512 are cut; a fixture without an address is on none */
function owners(fixtures, universe) {
    const result = []
    for (let c = 0; c < channelCount; c++)
        result.push(-1)
    const list = listOf(fixtures)
    for (let i = 0; i < list.length; i++) {
        const f = list[i]
        if (!f || f.universe !== universe || !(f.address >= 1))
            continue
        const first = f.address - 1
        const count = f.channels > 0 ? f.channels : 0
        for (let c = first; c < first + count && c < channelCount; c++)
            result[c] = i
    }
    return result
}

/** The names over the channels of $universe drawn on rows of $columns
 *  channels: each run of channels of one fixture, cut at the end of each
 *  row, { row, col, span, name, id, first } (first: it starts at the first
 *  channel of its fixture, not where a row cut it or where another fixture
 *  over it ended). Two fixtures side by side are two runs, also when their
 *  names are the same */
function runs(fixtures, universe, columns) {
    const list = listOf(fixtures)
    const own = owners(list, universe)
    const cols = columns > 0 ? columns : 32
    const result = []
    let c = 0
    while (c < channelCount) {
        const k = own[c]
        if (k < 0) {
            c++
            continue
        }
        let end = c + 1
        while (end < channelCount && own[end] === k && end % cols !== 0)
            end++
        result.push({ row: Math.floor(c / cols), col: c % cols, span: end - c, name: String(list[k].name || ""),
                      id: list[k].id, first: c === list[k].address - 1 })
        c = end
    }
    return result
}
