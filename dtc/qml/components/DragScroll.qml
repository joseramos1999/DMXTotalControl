/*
  DMX Total Control
  DragScroll.qml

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
 * Dragging near an edge of a list scrolls it, faster the nearer to the edge
 * (or past it): what is dragged reaches what was out of sight. `running`
 * while something is dragged; its edges count once the pointer has been in it
 * (a scene that comes from a list beside it doesn't move it on its way).
 */
FrameAnimation {
    id: scroller

    /** Whose edges count: a Flickable (also one that is not interactive)
     *  scrolls by itself, any other item on scrolled() */
    required property Item scrolls
    /** What is dragged, with a Drag: its hot spot is the pointer... */
    property Item dragged: null
    /** ... or, without one, where the pointer is in `scrolls`: kept by who drags */
    property point at

    /** The content moved by $dx, $dy pixels under the pointer, or (when it is
     *  no Flickable) has to; 0, 0: something else moved it (the wheel).
     *  Without a Drag item, who drags works out again what it does there */
    signal scrolled(real dx, real dy)

    /** How near to an edge it starts (px) */
    readonly property int edge: 40

    property bool inside: false
    // how far from each edge the pointer has been: a drag that starts near
    // one scrolls only if it goes nearer to it
    property real farLeft: 0
    property real farRight: 0
    property real farTop: 0
    property real farBottom: 0
    // pixels not scrolled yet (a content on half pixels is blurred)
    property real restX: 0
    property real restY: 0
    property real nudge: 0.01

    onRunningChanged: {
        inside = false
        farLeft = farRight = farTop = farBottom = restX = restY = 0
        look()
    }
    // (at every move, not at every frame: a quick hand is at the edge before
    // the next one)
    onAtChanged: look()
    readonly property Connections moves: Connections {
        target: scroller.running ? scroller.dragged : null
        function onXChanged() { scroller.look() }
        function onYChanged() { scroller.look() }
    }

    property bool own: false
    readonly property Connections others: Connections {
        target: scroller.running ? scroller.scrolls as Flickable : null
        function onContentXChanged() { if (!scroller.own) scroller.tell(0, 0) }
        function onContentYChanged() { if (!scroller.own) scroller.tell(0, 0) }
    }
    function tell(dx, dy) {
        scrolled(dx, dy)
        // another place is under it now: a Drag looks again only when its item
        // moves
        if (dragged) {
            dragged.x += nudge
            nudge = -nudge
        }
    }

    /** Where the pointer is in `scrolls`, and how far from its edges it has been */
    function look() {
        const p = dragged ? dragged.mapToItem(scrolls, dragged.Drag.hotSpot.x, dragged.Drag.hotSpot.y) : at
        const w = scrolls.width, h = scrolls.height
        inside = running && (inside || p.x >= 0 && p.x <= w && p.y >= 0 && p.y <= h)
        if (inside) {
            farLeft = Math.max(farLeft, Math.min(edge, p.x))
            farRight = Math.max(farRight, Math.min(edge, w - p.x))
            farTop = Math.max(farTop, Math.min(edge, p.y))
            farBottom = Math.max(farBottom, Math.min(edge, h - p.y))
        }
        return p
    }

    /** Pixels a second for a pointer at $to of the edge that has been at $far */
    function speed(to, far, size) {
        const depth = Math.min(1.2, (far - to) / edge)
        return depth > 0 ? depth * depth * Math.max(300, Math.min(1000, size * 0.8)) : 0
    }

    onTriggered: {
        const p = look()
        if (!inside)
            return
        const w = scrolls.width, h = scrolls.height
        // (not beside it: another list may scroll there)
        const time = Math.min(0.05, frameTime)
        restX += p.y < 0 || p.y > h ? 0 : time * (speed(w - p.x, farRight, w) - speed(p.x, farLeft, w))
        restY += p.x < 0 || p.x > w ? 0 : time * (speed(h - p.y, farBottom, h) - speed(p.y, farTop, h))
        let dx = Math.trunc(restX), dy = Math.trunc(restY)
        restX -= dx
        restY -= dy

        const list = scrolls as Flickable
        if (list) {
            const x = Math.max(list.originX, Math.min(list.originX + list.contentWidth - list.width, list.contentX + dx))
            const y = Math.max(list.originY, Math.min(list.originY + list.contentHeight - list.height, list.contentY + dy))
            dx = dx === 0 ? 0 : x - list.contentX
            dy = dy === 0 ? 0 : y - list.contentY
            own = true
            list.contentX += dx
            list.contentY += dy
            own = false
        }
        if (dx !== 0 || dy !== 0)
            tell(dx, dy)
    }
}
