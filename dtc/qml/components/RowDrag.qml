/*
  DMX Total Control
  RowDrag.qml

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
import DMXTotalControl

/**
 * The rows of a ListView dragged by a grip to another place: a line says
 * where they land, and near an edge the list goes on. The MouseArea of the
 * grip calls press(), move(), release() and cancel(); dropped() says the row
 * and before which one it was let go (the count: after the last one).
 */
Rectangle {
    id: drag

    required property ListView list
    /** The row pressed, and before which one it would land (-1: not dragged yet) */
    property int from: -1
    property int before: -1
    readonly property bool moving: before >= 0
    property real pressedY: 0

    signal dropped(int from, int before)

    function press(row, area, ev) {
        from = row
        scroller.at = area.mapToItem(list, ev.x, ev.y)
        pressedY = scroller.at.y
    }
    function move(area, ev) {
        if (from < 0)
            return
        scroller.at = area.mapToItem(list, ev.x, ev.y)
        // (a hand that trembles drags nothing)
        if (moving || Math.abs(scroller.at.y - pressedY) > 6)
            look()
    }
    function look() {
        const at = list.contentY + scroller.at.y
        const row = list.indexAt(list.width / 2, at)
        const item = row < 0 ? null : list.itemAtIndex(row)
        if (item) {
            const below = at > item.y + item.height / 2
            before = below ? row + 1 : row
            y = below ? item.y + item.height : item.y - height
        } else if (at < list.originY) {
            before = 0
            y = list.originY
        } else if (at >= list.originY + list.contentHeight) {
            before = list.count
            y = list.originY + list.contentHeight - height
        }
    }
    function release() {
        const row = from, place = before
        // (what is being typed in a row is of that row: before it moves. The
        // list, a focus scope, would leave the keyboard in the field)
        if (place >= 0)
            forceActiveFocus()
        cancel()
        if (place >= 0)
            dropped(row, place)
    }
    function cancel() { from = -1; before = -1 }

    parent: list.contentItem
    visible: moving
    z: 10
    width: list.width
    height: 3
    radius: 1
    color: Theme.accent

    DragScroll {
        id: scroller
        scrolls: drag.list
        running: drag.moving
        onScrolled: drag.look()
    }
}
