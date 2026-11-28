/*
  DMX Total Control
  devicetoasts.js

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

// Parte 2 · 4: what the MIDI controllers that come and go say (Main.qml,
// ControlMapper::controllerChanged), one device at a time. A flaky cable
// says at most one thing per device every windowMs, the last state winning:
// what a device says while its message is still on screen (or waits its
// turn in the toasts) takes its place there at once; what it says after
// that message went, sooner than windowMs after it was said, waits until
// then, and only its last state is said (nothing when that is what was said
// last). Plain functions on a state, the time given to them (the backend
// test runs them)

var windowMs = 5000

/** No device said anything yet */
function create() {
    return { devices: {} }
}

/** The device $key has $text to say ($error: red) at $now; $queued: a
 *  message of its own is still on screen or waiting in the toasts (it is
 *  replaced there). @return the message to show now ({ key, text, error }),
 *  or null: it waits (nextCheck(), due()) */
function add(state, key, text, error, now, queued) {
    text = text === undefined || text === null ? "" : String(text)
    if (text.length === 0)
        return null
    let device = state.devices[key]
    if (!device) {
        device = { at: -1, text: "", error: false, pending: null }
        state.devices[key] = device
    }
    if (queued || device.at < 0 || now - device.at >= windowMs) {
        device.at = now
        device.text = text
        device.error = !!error
        device.pending = null
        return { key: key, text: text, error: !!error }
    }
    // (the one before it already went: this one waits, the last one wins)
    device.pending = { text: text, error: !!error }
    return null
}

/** In how many ms due() has something to say; -1: nothing waits */
function nextCheck(state, now) {
    let next = -1
    for (const key in state.devices) {
        const device = state.devices[key]
        if (!device.pending)
            continue
        const wait = Math.max(0, device.at + windowMs - now)
        next = next < 0 ? wait : Math.min(next, wait)
    }
    return next
}

/** The messages that waited and are due at $now, in the order of their
 *  devices: [{ key, text, error }] (the last state of each; none for a
 *  device whose last state is what it said last) */
function due(state, now) {
    const messages = []
    for (const key in state.devices) {
        const device = state.devices[key]
        if (!device.pending || now - device.at < windowMs)
            continue
        const pending = device.pending
        device.pending = null
        if (pending.text === device.text && pending.error === device.error)
            continue
        device.at = now
        device.text = pending.text
        device.error = pending.error
        messages.push({ key: key, text: pending.text, error: pending.error })
    }
    return messages
}

/** (w8fix) What the row of a device in Mapeos shows of what the health pilot
 *  says of it ($problem, of Core.health.problems, or null), its own state
 *  being $row ({ kind, waiting, ledsWaiting, openFailed }). A MIDI
 *  controller's row knows its state at once, the pilot up to a second
 *  later: the pilot's controller problem of a MIDI row that is fine again
 *  (it came back) is the one just gone, not shown (no taller row with
 *  «… desconectada» under «MIDI · universo 1»). @return the problem, or null */
function rowHealth(problem, row) {
    if (!problem)
        return null
    if (problem.source === "controllers" && row.kind === "midi" && !row.waiting && !row.ledsWaiting && !row.openFailed)
        return null
    return problem
}
