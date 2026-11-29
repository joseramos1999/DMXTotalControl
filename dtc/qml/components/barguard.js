/*
  DMX Total Control
  barguard.js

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

// Parte 2 · 4 (w10a, from the review of item 4): the bars above the pages
// (Main.qml) and the page under them, against the second tap of a quick
// double tap. A bar that came or moved (a bar above it came, went or
// changed its height, for any reason: its ×, a button, by itself, a change
// of page, a key, a pad, the phone) takes no click for 500 ms: what is
// under the hand is no longer what the hand aimed at. The page under the
// bars only after a bar was closed by hand (its ×, a button of its own that
// makes it go): a bar that comes or goes by itself never costs a tap of the
// show. Never the show stop nor «Disarm» (they make the show safer), nor
// the keys, the pads or the phone. Plain functions on a state
// (components/BarGuard.qml holds one; the backend test runs them)

/** How long a bar that moved, or the page, takes no click */
var guardMs = 500

/** Nothing guarded, its bar not seen yet */
function create() {
    return { shown: false, y: 0, height: 0, until: 0 }
}

/** Where its bar is now: $shown on screen, its $y in the column of the bars
 *  and its $height. It came, or a bar above it came, went or changed its
 *  height (its y), or its own height changed (its buttons, centred, moved):
 *  guarded from $now. Hidden, there is nothing to guard.
 *  @return true when it is guarded from now */
function place(state, shown, y, height, now) {
    shown = !!shown
    const moved = shown && (!state.shown || y !== state.y || height !== state.height)
    state.shown = shown
    state.y = y
    state.height = height
    if (moved)
        arm(state, now)
    return moved
}

/** Guarded from $now for 500 ms (a bar that moved; the page, once a bar was
 *  closed by hand), whatever was left of it (a clock put back included) */
function arm(state, now) {
    state.until = now + guardMs
}

/** (w10fix) A bar closed by hand at $now (its ×, a button of its own, at
 *  the click): the page under the bars guarded from $now for 500 ms only
 *  when that bar went then ($shown false). Held a moment in its place
 *  («Understood», «Back» on a live page) or behind a dialog that asks first
 *  (the password, «Save changes?»), nothing moved under the hand: no tap of
 *  the show is lost to it.
 *  @return true when it is guarded from now */
function closed(state, shown, now) {
    if (shown)
        return false
    arm(state, now)
    return true
}

/** @return how long it stays guarded from $now, in ms (0: it takes clicks).
 *  Never more than 500: a clock put back never keeps it guarded */
function left(state, now) {
    const ms = state.until - now
    return ms > 0 && ms <= guardMs ? ms : 0
}

/** @return true while a click on it does nothing */
function guarded(state, now) {
    return left(state, now) > 0
}
