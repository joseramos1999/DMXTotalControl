/*
  DMX Total Control
  opennotice.js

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

// Parte 2 · 3a (w4a): what a show says by itself when it opens (a previous
// version open, a show saved by a newer version). On the setup pages it is
// a bar, as long as it lasts. On the live pages (Main.qml livePage: the
// SHOW, Live and the kiosk) a bar would move the buttons under the
// operator's hand: there it is one toast, once, when the show opens there.
// Not again at a change of page (on a setup page the bar says it), and not
// over the dialogs of the start: while the toasts are held it waits, and is
// said once they are let go, of the show open then. The same for the notice
// of the check of the setup (Parte 2 · 6) and for a new MIDI controller
// offered (Parte 2 · 4, D3: its key is the controller offered, "" once the
// offer went; said when it is offered on a live page). Plain functions on a
// state (the backend test runs them)

/** Nothing said yet */
function create() {
    return { key: "", pending: false }
}

/** What the show open has to say is now $key: "" when nothing (a show
 *  without it, or it went: a Save, another show); another key is another
 *  show that opened with it, to be said. The same key again (its bar
 *  hidden, a look at its folder) says nothing new.
 *  @return true when one waits to be said */
function changed(state, key) {
    key = key === undefined || key === null ? "" : String(key)
    if (key === state.key)
        return state.pending
    state.key = key
    state.pending = key.length > 0
    return state.pending
}

/** Its moment ($held: the toasts wait for a dialog; $live: a live page on
 *  screen). Once not held it is decided, once: on a live page the toast,
 *  on a setup page nothing (its bar is there).
 *  @return true when the toast is to be shown now */
function take(state, held, live) {
    if (!state.pending || held)
        return false
    state.pending = false
    return !!live
}
