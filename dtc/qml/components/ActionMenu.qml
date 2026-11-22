/*
  DMX Total Control
  ActionMenu.qml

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
import QtQuick.Controls
import DMXTotalControl

/** A menu of actions on something (a right click): a card with rounded
 *  corners and a shadow, for a MenuHeader that says what it acts on, the
 *  MenuSection titles and the compact ActionMenuItem rows (a glyph before
 *  each text, a switch for what is on or off). As wide as its widest entry,
 *  as AppMenu. Drawn inside the window (Popup.Item): its shadow and the
 *  notes beside its entries are never cut, and the grabs show it as it is.
 *  A right click opens it with popupAt, never with an entry under the pointer;
 *  a button opens it under itself with popupBelow. An ActionMenu inside it is
 *  a submenu (its title the text of the entry, its glyph before it) */
AppMenu {
    id: menu

    popupType: Popup.Item
    // (never against the edge of the window)
    margins: Theme.spacing
    topPadding: 4
    bottomPadding: 4
    leftPadding: 0
    rightPadding: 0

    /** The glyph of its entry when it is the submenu of another ActionMenu */
    property string glyph: ""
    /** ... and the short text on the right of that entry (why it is disabled) */
    property string hint: ""

    // (the entries made from an Action or a submenu: a submenu shows its
    // glyph and its hint)
    delegate: ActionMenuItem {
        glyph: subMenu && subMenu.glyph !== undefined ? subMenu.glyph : ""
        hint: subMenu && subMenu.hint !== undefined ? subMenu.hint : ""
    }

    /** Opens it at $x, $y of $item as a context menu opens: below and to the
     *  right of the point, else above it and/or to its left, so the pointer is
     *  never on an entry when it opens (a click in place must not run one) */
    function popupAt(item, x, y) {
        below = null
        pointAt = item.mapToItem(null, x, y)
        popup(item, x + 1, y + 1)
        place()
    }
    /** Opens it under $item (a button), aligned on its left edge (on its right
     *  edge with alignRight), else above it when there is no room below */
    function popupBelow(item, alignRight) {
        below = item
        belowRight = alignRight === true
        pointAt = item.mapToItem(null, 0, 0)
        popup(item, 0, item.height + 2)
        place()
    }
    /** Where popupAt asked for it, in the window (-1, -1: opened with popup(),
     *  placed as usual) */
    property point pointAt: Qt.point(-1, -1)
    /** The button popupBelow opened it under (null: popupAt or popup()) */
    property Item below: null
    property bool belowRight: false
    // (its size is known only once its list is laid out, and changes with
    // the entries it shows)
    onHeightChanged: if (visible) place()
    onWidthChanged: if (visible) place()
    onClosed: { pointAt = Qt.point(-1, -1); below = null }
    /** Puts it beside pointAt (or under the button of popupBelow), inside the
     *  window and its margins */
    function place() {
        // (the window, not the overlay: that one may have no size yet the
        // first time a menu opens)
        const win = parent ? parent.Window.window : null
        if (!win || pointAt.x < 0)
            return
        const ww = win.width, wh = win.height
        const m = margins, w = width, h = height
        if (below) {
            const b = below.mapToItem(null, 0, 0)
            let bx = belowRight ? b.x + below.width - w : b.x
            let by = b.y + below.height + 2
            // (above the button when there is no room below)
            if (by + h > wh - m && b.y - h - 2 >= m)
                by = b.y - h - 2
            bx = Math.max(m, Math.min(bx, ww - m - w))
            by = Math.max(m, Math.min(by, wh - m - h))
            const q = parent.mapFromItem(null, bx, by)
            x = q.x
            y = q.y
            return
        }
        const px = pointAt.x, py = pointAt.y
        let sx = px + 1, sy = py + 1
        // above the point, and/or to its left
        if (sy + h > wh - m)
            sy = py - h - 1
        if (sx + w > ww - m)
            sx = px - w - 1
        sx = Math.max(m, Math.min(sx, ww - m - w))
        sy = Math.max(m, Math.min(sy, wh - m - h))
        // (no room on either side: beside the pointer, as high as it fits)
        if (px >= sx && px <= sx + w && py >= sy && py <= sy + h)
            sx = px + 2 + w <= ww - m ? px + 2 : Math.max(m, px - w - 2)
        const p = parent.mapFromItem(null, sx, sy)
        x = p.x
        y = p.y
    }

    // plain rectangles: the software renderer draws them too
    background: Item {
        implicitWidth: 200
        implicitHeight: 40
        // the shadow, a little lower
        Rectangle {
            anchors { fill: parent; topMargin: 3; bottomMargin: -3; leftMargin: -1; rightMargin: -1 }
            radius: Theme.radius + 1
            color: Theme.shadow
        }
        Rectangle {
            anchors.fill: parent
            radius: Theme.radius
            color: Theme.surface
            border.color: Theme.borderStrong
        }
    }
}
