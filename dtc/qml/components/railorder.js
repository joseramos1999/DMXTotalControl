/*
  DMX Total Control
  railorder.js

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

// (Barra de pestañas · ola 1) The tabs of the rail on the left of the
// window (Main.qml, components/NavRail.qml): their order and the hidden
// ones, as this computer keeps them (Core.settings.railOrder, railHidden).
// Plain functions, nothing of Qt: the backend test runs them.
//
// $table: the pages of the program, in the order of a new rail, each
// { id, utility, always }: utility, a tab an update brings (it comes off
// the rail, «New», until it is put on it); always, the one never hidden
// (Options: the way back).
// $saved: the order saved (every id: the hidden ones, and the ones this
// version doesn't know, from a newer one, kept in their place; [] the
// order of a new rail). $hidden: the ids hidden.
// Hiding is not locking: a page off the rail still opens with its key, a
// mapping, a link of «Revisar»; the locks of the screens protect a page.

/** The most ids an order keeps */
var maxIds = 64

/** An id as the settings keep it: a lower case letter, then lower case
 *  letters, digits and «-», 32 at most */
function validId(id) {
    return typeof id === "string" && /^[a-z][a-z0-9-]{0,31}$/.test(id)
}

/** $value as a plain array: a QStringList of Core.settings comes as a
 *  sequence, not an Array (Array.isArray says false); anything else, [] */
function listOf(value) {
    if (value === null || value === undefined || typeof value === "string" || typeof value.length !== "number")
        return []
    return Array.prototype.slice.call(value)
}

/** The page $id of $table (null: none of this version) */
function entryOf(table, id) {
    return (table || []).find(t => t.id === id) || null
}

function known(table, id) {
    return entryOf(table, id) !== null
}

/** The whole order: the saved one (each valid id once, the ones this
 *  version doesn't know kept in their place), then each page it lacks,
 *  after the one before it in $table (first when none of those is in it) */
function order(table, saved) {
    const result = []
    for (const id of listOf(saved))
        if (validId(id) && result.indexOf(id) < 0 && result.length < maxIds)
            result.push(id)
    const list = table || []
    for (let i = 0; i < list.length; i++) {
        const id = list[i].id
        if (result.indexOf(id) >= 0)
            continue
        let at = 0
        for (let j = i - 1; j >= 0; j--) {
            const before = result.indexOf(list[j].id)
            if (before >= 0) {
                at = before + 1
                break
            }
        }
        result.splice(at, 0, id)
    }
    return result
}

/** The tabs an update brought and the rail doesn't have yet (not in the
 *  saved order): off the rail, «New», until the rail is changed */
function fresh(table, saved) {
    const s = listOf(saved)
    return (table || []).filter(t => t.utility === true && s.indexOf(t.id) < 0).map(t => t.id)
}

/** Whether $id is off the rail: hidden, or brought by an update and not
 *  put on it yet. Never the one always on it */
function isHidden(table, saved, hidden, id) {
    const t = entryOf(table, id)
    if (t !== null && t.always === true)
        return false
    return listOf(hidden).indexOf(id) >= 0 || fresh(table, saved).indexOf(id) >= 0
}

/** The ids on the rail, in its order (the pages of this version only) */
function visible(table, saved, hidden) {
    return order(table, saved).filter(id => known(table, id) && !isHidden(table, saved, hidden, id))
}

/** The ids of this version off the rail, in its order */
function offRail(table, saved, hidden) {
    return order(table, saved).filter(id => known(table, id) && isHidden(table, saved, hidden, id))
}

/** The rail drawn: its tabs ({ id, temporary: false }), and the page on
 *  screen at its end when it is off the rail (temporary: true; it goes
 *  when another page is shown) */
function tabs(table, saved, hidden, shownId) {
    const ids = visible(table, saved, hidden)
    const result = ids.map(id => ({ id: id, temporary: false }))
    if (known(table, shownId) && ids.indexOf(shownId) < 0)
        result.push({ id: shownId, temporary: true })
    return result
}

/** The rail as it is saved after a change ({ order, hidden }): the whole
 *  order, and every id off the rail (the tabs an update brought too: kept
 *  off it, no longer new; the hidden ones this version doesn't know kept) */
function settle(table, saved, hidden) {
    const ids = order(table, saved)
    return { order: ids, hidden: ids.filter(id => isHidden(table, saved, hidden, id)) }
}

/** $id hidden ($off) or put back on the rail. The one always on it stays */
function setHidden(table, saved, hidden, id, off) {
    const now = settle(table, saved, hidden)
    const t = entryOf(table, id)
    if (t === null || (off && t.always === true))
        return now
    const list = now.hidden.filter(h => h !== id)
    if (off)
        list.push(id)
    return { order: now.order, hidden: now.order.filter(x => list.indexOf(x) >= 0) }
}

/** Whether $id can go $delta places among the tabs on the rail (-1 up,
 *  1 down) */
function canMove(table, saved, hidden, id, delta) {
    const on = visible(table, saved, hidden)
    const k = on.indexOf(id)
    return k >= 0 && delta !== 0 && k + delta >= 0 && k + delta < on.length
}

/** $id one place up ($delta -1) or down (1) among the tabs on the rail:
 *  before (after) the tab it passes; the ones off it keep their places */
function move(table, saved, hidden, id, delta) {
    const now = settle(table, saved, hidden)
    if (!canMove(table, saved, hidden, id, delta))
        return now
    const on = visible(table, saved, hidden)
    const other = on[on.indexOf(id) + delta]
    const ids = now.order.filter(x => x !== id)
    const at = ids.indexOf(other)
    ids.splice(delta < 0 ? at : at + 1, 0, id)
    return { order: ids, hidden: now.hidden }
}

/** Whether the rail is not the one of a new install (its tabs or their
 *  order): «Reset the rail» has something to do */
function changed(table, saved, hidden) {
    return visible(table, saved, hidden).join(",") !== visible(table, [], []).join(",")
}

/** The id of the tab $n of the rail (0: the first, Ctrl+1), the pages of
 *  the SHOW fixed on it ($pinned, their tab ids) after the tabs of the
 *  program; "" none */
function nth(table, saved, hidden, n, pinned) {
    const on = visible(table, saved, hidden).concat(listOf(pinned))
    return n >= 0 && n < on.length ? on[n] : ""
}

/** (Barra de pestañas · ola 3) The tabs drawn ($tabs, of tabs()) with the
 *  pages of the SHOW fixed on the rail ($pinned: their tab ids, in their
 *  order; the show keeps them): after the tabs of the program (the ones of
 *  every show keep their places), before the page on screen off the rail.
 *  Each fixed one { id, temporary: false, pinned: true } */
function withPinned(tabs, pinned) {
    const list = tabs || []
    const fixed = listOf(pinned).map(id => ({ id: id, temporary: false, pinned: true }))
    return list.filter(t => t.temporary !== true).concat(fixed).concat(list.filter(t => t.temporary === true))
}

/** How tall a tab is on a rail of $room px with $count tabs: from 66 px
 *  down to 48 px, then the rail scrolls */
function buttonHeight(room, count, spacing) {
    return Math.max(48, Math.min(66, room / Math.max(1, count) - spacing))
}
