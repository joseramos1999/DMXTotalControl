/*
  DMX Total Control
  toastqueue.js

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

// The messages at the bottom of the window (Main.qml showMessage): one on
// screen at a time and none stepping on another. What comes while one is
// read waits its turn; messages that come together show together. Plain
// functions on a state, the time given to them (the backend test runs them)

// messages that come within this many ms of each other show together, one
// under the other
var mergeMs = 500
// how long the one on screen is read at least before another takes its
// place (an error is never replaced by an information: it waits for it)
var seenInfoMs = 1500
var seenErrorMs = 4000
// how long one stays when nothing else comes: an information, as long as it
// takes to read it
var showInfoMs = 3200
var readMs = 60
var showErrorMs = 8000
// waiting, at most (the oldest information goes first)
var maxWaiting = 4
// lines on screen together, at most
var maxLines = 5
// (w2fix) waiting while held (the dialog of the start after a crash), at
// most: those are never dropped for the ones that come after
var maxHeld = 12

/** A queue with nothing on screen */
function create() {
    return { shown: [], shownAt: 0, lastAt: 0, closesAt: 0, waiting: [], held: false }
}

/** (w2fix) Held: what comes waits (nothing shows over the dialog of the
 *  start after a crash, nor runs its time there unread); the one on screen
 *  already goes at its time */
function hold(state) {
    state.held = true
}

/** ... let go: what waited shows now, together as it came at once (the
 *  errors first: the show that couldn't be opened before its parks).
 *  @return true when the screen changed */
function release(state, now) {
    if (!state.held)
        return false
    state.held = false
    const errors = state.waiting.filter(e => e.error)
    const infos = state.waiting.filter(e => !e.error)
    state.waiting = errors.concat(infos)
    for (const e of state.waiting)
        e.at = now
    return tick(state, now)
}

/** At most maxWaiting of those that came while not held (the oldest
 *  information goes first, else the oldest error) */
function trim(state) {
    while (state.waiting.filter(e => !e.kept).length > maxWaiting) {
        let index = state.waiting.findIndex(e => !e.kept && !e.error)
        if (index < 0)
            index = state.waiting.findIndex(e => !e.kept)
        state.waiting.splice(index, 1)
    }
}

function hasError(entries) {
    return entries.some(e => e.error)
}

/** (w3fix) A warning (the show is saved, but its previous version isn't
 *  kept): its own colour, as long on screen as an error, but an error
 *  still takes its place and none waits for it */
function hasWarning(entries) {
    return entries.some(e => e.warning)
}

/** (w4fix) A long information (what a show says once when it opens on a
 *  live page): its colour, as long on screen and read as a warning */
function hasLong(entries) {
    return entries.some(e => e.long)
}

/** How long $entries stay, and are read before the next one */
function longer(entries) {
    return hasError(entries) || hasWarning(entries) || hasLong(entries)
}

/** What the toast shows: its lines, one under the other */
function text(state) {
    return state.shown.map(e => e.text).join("\n")
}

/** How long what is on screen stays when nothing else comes */
function staysMs(state) {
    return longer(state.shown) ? showErrorMs : Math.max(showInfoMs, Math.min(showErrorMs, text(state).length * readMs))
}

function isError(state) {
    return hasError(state.shown)
}

/** A warning on screen (and no error: the error's colour wins) */
function isWarning(state) {
    return !hasError(state.shown) && hasWarning(state.shown)
}

function visible(state) {
    return state.shown.length > 0
}

/** $entries on screen now */
function show(state, entries, now) {
    state.shown = entries
    state.shownAt = now
    state.lastAt = Math.max.apply(null, entries.map(e => e.at))
    state.closesAt = now + staysMs(state)
}

/** The first waiting from $index (only errors: $errorsOnly) and the ones
 *  that came with it, out of the line */
function takeGroup(state, index, errorsOnly) {
    const group = state.waiting.splice(index, 1)
    while (index < state.waiting.length && group.length < maxLines) {
        const next = state.waiting[index]
        if (next.at - group[group.length - 1].at >= mergeMs || (errorsOnly && !next.error))
            break
        group.push(state.waiting.splice(index, 1)[0])
    }
    return group
}

function sameEntry(a, b) {
    return b.key.length > 0 ? a.key === b.key
                            : a.key.length === 0 && a.text === b.text && a.error === b.error && a.warning === b.warning
                              && a.long === b.long
}

/** A message: $key (may be empty) names it, a message with the same key
 *  replaces it on screen or in the line; $warning (optional, w3fix): a
 *  warning; $long (optional, w4fix): an information as long as a warning.
 *  @return true when the screen changed */
function add(state, text, error, key, now, warning, long) {
    text = text === undefined || text === null ? "" : String(text)
    if (text.length === 0)
        return false
    const entry = { text: text, error: !!error, warning: !error && !!warning, long: !error && !!long,
                    key: key ? String(key) : "", at: now }

    // the same message (its key) on screen: in its place
    const onScreen = state.shown.findIndex(e => sameEntry(e, entry))
    if (onScreen >= 0) {
        const old = state.shown[onScreen]
        if (old.text === entry.text && old.error === entry.error && old.warning === entry.warning && old.long === entry.long) {
            // (again: it stays its time once more, unless others wait)
            if (state.waiting.length === 0)
                state.closesAt = now + staysMs(state)
            return false
        }
        state.shown[onScreen] = entry
        // (one of the same key that waits is old news)
        state.waiting = state.waiting.filter(e => !(entry.key.length > 0 && e.key === entry.key))
        show(state, state.shown, now)
        return true
    }
    // ... or waiting: in its place in the line, with the time it came first
    // (the line stays in the order they came: one that came 500 ms after
    // it never shows together with it)
    const waiting = state.waiting.findIndex(e => sameEntry(e, entry))
    if (waiting >= 0) {
        entry.at = state.waiting[waiting].at
        entry.kept = state.waiting[waiting].kept
        state.waiting[waiting] = entry
        return false
    }
    // (w2fix) held: it waits, kept (none dropped for the ones that come
    // after it is let go)
    if (state.held) {
        entry.kept = true
        state.waiting.push(entry)
        while (state.waiting.length > maxHeld) {
            const info = state.waiting.findIndex(e => !e.error)
            state.waiting.splice(info >= 0 ? info : 0, 1)
        }
        return false
    }
    // nothing on screen: at once
    if (state.shown.length === 0) {
        show(state, [entry], now)
        return true
    }
    // together with the one on screen (they came at once: a show that opens)
    if (now - state.lastAt < mergeMs && state.shown.length < maxLines && state.waiting.length === 0) {
        const entries = state.shown.concat([entry])
        show(state, entries, now)
        return true
    }
    // it waits its turn (too many: the oldest information goes, else the
    // oldest error; never one kept while held)
    state.waiting.push(entry)
    trim(state)
    return tick(state, now)
}

/** The time goes on: the one on screen goes at its time, or gives its place
 *  to the next once it was read. @return true when the screen changed */
function tick(state, now) {
    let changed = false
    if (state.shown.length > 0 && now >= state.closesAt) {
        state.shown = []
        changed = true
    }
    // (held: nothing new on screen)
    if (state.waiting.length === 0 || state.held)
        return changed
    if (state.shown.length === 0) {
        show(state, takeGroup(state, 0, false), now)
        return true
    }
    const seen = now - state.shownAt
    if (hasError(state.shown)) {
        // an error on screen: only another error takes its place
        const error = state.waiting.findIndex(e => e.error)
        if (error >= 0 && seen >= seenErrorMs) {
            show(state, takeGroup(state, error, true), now)
            return true
        }
    } else if (seen >= (longer(state.shown) ? seenErrorMs : seenInfoMs)) {
        // (w3fix: a warning is read as long as an error; w4fix: a long
        // information too)
        show(state, takeGroup(state, 0, false), now)
        return true
    }
    return changed
}

/** Its × : the next one, if any, at once */
function close(state, now) {
    state.shown = []
    tick(state, now)
    return true
}

/** (Parte 2 · 4) A message of $key on screen or waiting its turn (the
 *  controllers that come and go: devicetoasts.js) */
function has(state, key) {
    key = key ? String(key) : ""
    return key.length > 0 && (state.shown.some(e => e.key === key) || state.waiting.some(e => e.key === key))
}

/** (Parte 2 · 4, D3) The messages of $key that wait their turn (also held),
 *  out of the line: what they say is no longer true (a new controller
 *  offered, gone or enabled before its turn came). The one on screen stays
 *  its time. @return true when one was taken out */
function remove(state, key) {
    key = key ? String(key) : ""
    const before = state.waiting.length
    if (key.length > 0)
        state.waiting = state.waiting.filter(e => e.key !== key)
    return state.waiting.length !== before
}

/** In how many ms tick() may change something; -1: nothing to wait for */
function nextCheck(state, now) {
    // (held: only the one on screen, at its time)
    if (state.held)
        return state.shown.length > 0 ? Math.max(0, state.closesAt - now) : -1
    if (state.shown.length === 0)
        return state.waiting.length > 0 ? 0 : -1
    let at = state.closesAt
    if (state.waiting.length > 0) {
        if (hasError(state.shown)) {
            if (state.waiting.some(e => e.error))
                at = Math.min(at, state.shownAt + seenErrorMs)
        } else {
            at = Math.min(at, state.shownAt + (longer(state.shown) ? seenErrorMs : seenInfoMs))
        }
    }
    return Math.max(0, at - now)
}
