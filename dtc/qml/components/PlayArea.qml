/*
  DMX Total Control
  PlayArea.qml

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

/**
 * The press of a button that plays: down() as soon as it is pressed and up()
 * when it is let go. A finger on a list that scrolls may be there to move the
 * list: a tap plays when it leaves, and a swipe plays nothing.
 */
MouseArea {
    id: area

    /** It plays while it is held (a flash): at once, and no list takes the press away */
    property bool held: false
    /** It is for now, whatever the finger does next (Stop all, the Tap) */
    property bool atOnce: false

    signal down()
    signal up()
    /** The right button, at $x, $y */
    signal rightPressed(real x, real y)

    /** Between down() and up() */
    property bool playing: false
    property bool waiting: false
    // (TouchMenu: a finger held is a scene held, not its menu)
    readonly property bool holdStays: true

    /** It is in a list with something out of sight */
    function inList() {
        for (let i = parent; i; i = i.parent) {
            const list = i as Flickable
            if (list && list.interactive && (list.contentHeight > list.height + 1 || list.contentWidth > list.width + 1))
                return true
        }
        return false
    }

    acceptedButtons: Qt.LeftButton | Qt.RightButton
    preventStealing: held
    onPressed: (ev) => {
        if (ev.button === Qt.RightButton) {
            rightPressed(ev.x, ev.y)
            return
        }
        waiting = !held && !atOnce && ev.source !== Qt.MouseEventNotSynthesized && inList()
        if (!waiting) {
            playing = true
            down()
        }
    }
    onReleased: (ev) => {
        if (ev.button !== Qt.LeftButton)
            return
        if (waiting && contains(Qt.point(ev.x, ev.y))) {
            playing = true
            down()
        }
        end()
    }
    // (the list took it, or its page went away: what was held is let go)
    onCanceled: end()
    function end() {
        waiting = false
        if (playing) {
            playing = false
            up()
        }
    }
}
