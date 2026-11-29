/*
  DMX Total Control
  BarGuard.qml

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

import QtQuick
import "barguard.js" as Guard

/**
 * Over a bar above the pages, or over the pages (Main.qml): while it guards,
 * a press, a tap, a click or a double click on it does nothing, with the
 * mouse or a touch, nor reaches the pointer handlers of what is under it (a
 * fader's double tap). The pointer over it, the wheel, the keyboard focus
 * and a press begun before go on: it is never seen. It guards for 500 ms
 * after the bar it watches came or moved (watched), or after arm() (the
 * page, once a bar was closed by hand and went: closedByHand()); a timer
 * always ends it
 * (components/barguard.js)
 */
MouseArea {
    id: guard

    /** The bar it watches (its parent): it guards when the bar came or
     *  moved. null: only arm() and closedByHand() */
    property Item watched: null
    /** Guarding now: a press on it does nothing */
    property bool guarding: false
    property var times: Guard.create()

    /** It guards from now, 500 ms */
    function arm() {
        Guard.arm(guard.times, Date.now())
        guard.refresh()
    }
    /** (w10fix) A bar closed by hand ($bar, at a click on its × or on a
     *  button of its own): it guards from now, 500 ms, only when that bar
     *  went (held in its place, or a dialog asked first: nothing moved) */
    function closedByHand(bar) {
        if (Guard.closed(guard.times, !!(bar && bar.visible), Date.now()))
            guard.refresh()
    }
    /** Guarding while its time lasts (a late timer, a clock put back:
     *  never longer than 500 ms) */
    function refresh() {
        const left = Guard.left(guard.times, Date.now())
        guard.guarding = left > 0
        if (left > 0) {
            release.interval = left
            release.restart()
        } else {
            release.stop()
        }
    }
    function place() {
        if (guard.watched && Guard.place(guard.times, guard.watched.visible, guard.watched.y,
                                         guard.watched.height, Date.now()))
            guard.refresh()
    }

    enabled: guarding
    acceptedButtons: Qt.AllButtons
    // (a double click never reaches the handlers: the MouseArea takes it.
    // Nothing of the wheel, the hover or the cursor here: the wheel and the
    // pointer over it go through to what is under it)
    onDoubleClicked: (mouse) => mouse.accepted = true

    // the press, also a touch: its exclusive grab until the release. Before
    // the items under it (they never see it), and the pointer handlers under
    // it leave a point a handler holds
    TapHandler {
        enabled: guard.guarding
        gesturePolicy: TapHandler.ReleaseWithinBounds
        acceptedButtons: Qt.AllButtons
        grabPermissions: PointerHandler.TakeOverForbidden
    }
    Timer {
        id: release
        onTriggered: guard.refresh()
    }
    Connections {
        target: guard.watched
        function onYChanged() { guard.place() }
        function onHeightChanged() { guard.place() }
        function onVisibleChanged() { guard.place() }
    }
    Component.onCompleted: guard.place()
}
