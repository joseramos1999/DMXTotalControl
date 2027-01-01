/*
  DMX Total Control
  StagePlan.qml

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
import DMXTotalControl.Backend
import "planpick.js" as Pick

/**
 * Top-down 2D stage plan. Fixtures are placed in millimeters; the plan
 * scales to fit, the wheel zooms and a right (or middle) drag moves it.
 * Click to select, Ctrl/Shift+click to add, Alt to take out; drag on the
 * empty stage for a rectangle (numbered the way it is drawn), a lasso or a
 * stroke (numbered as the fixtures are touched): the numbers show while it
 * is drawn and the selection changes once, when it ends. «Encuadrar» frames
 * the selection; a finger held on a fixture opens its menu, as a right
 * click. Drag fixtures to move them when editable. Fixtures with several
 * heads (bars, matrices) show their cells.
 * Each fixture shows the glyph of its kind (a moving head, a strobe, a CO2
 * jet...) in the colour of its type (beside its cells, smaller), which the
 * legend lists: a click there selects the fixtures of a type. The stage
 * fits beside or below the legend. Live, each fixture shows its colour,
 * dimmer, strobe and gobo. Editable (the Patch page), each side of the
 * stage has a «−» and a «+» outside it: a metre less or more on that side,
 * the fixtures staying where they are on the stage. Fixtures can be locked
 * (lockedIds: groups isolated on the plan of the Patch or of «Programar»):
 * faded, nothing selects or moves them, and a chip says so (lockText, by
 * default from lockGroups), with an × that asks to unlock them.
 */
Rectangle {
    id: plan

    property var fixtures: []
    property var selection: []
    /** Fixtures with a ring round them: those NEXT / PREV goes through */
    property var marked: []
    property bool editable: false
    /** Show what each fixture outputs */
    property bool live: false
    /** Live, what is programmed instead (Blind) */
    property bool programmed: false
    /** What a drag on the empty stage draws: "band" (a rectangle: its
     *  fixtures numbered the way it is drawn, planpick.js sense), "lasso"
     *  (around them: the reading order of the plan) or "stroke" (across
     *  them: the order they are touched in; a press on a fixture starts it) */
    property string pickTool: "band"
    /** «Sumar» ("add") or «Quitar» ("remove") of the page: clicks and
     *  gestures add or take out without a key; "": as the keys say */
    property string pickMode: ""
    /** A click that misses every fixture picks the nearest one within
     *  Pick.nearRadius px of its centre (else it empties the selection) */
    property bool nearPick: false
    property real zoom: 1
    property point pan: Qt.point(0, 0)
    /** "select": click and draw around fixtures; "move": drag them (the whole
     *  selection), dragging the empty stage moves the view */
    property string tool: "select"
    /** Grid step in mm the moved fixtures land on (0: free) */
    property real snap: 0
    /** What it says under each fixture (planpick.js label): "name",
     *  "number", "address", "numberName", "numberAddress" or "none" */
    property string labels: "name"
    /** The legend: the fixture types, their glyph and colour */
    property bool showLegend: true
    /** Core.patch.fixtureTypes: [{ key, manufacturer, model, kind, colorIndex, count, ids }] */
    readonly property var types: Core.patch.fixtureTypes
    /** The fixtures with parked channels (a lock on them) */
    readonly property var parked: Core.safety.parkedFixtures
    /** The heads held still under the movements («Fijar»): a lock too */
    property var heldIds: []

    // something dragged on the plan: where it was taken (mm of the stage) and
    // where the pointer is (px). How far it has gone follows from both: right
    // too when the view moves or zooms on the way
    property bool dragging: false
    property point pressedAt
    property point dragFrom
    property point dragTo
    readonly property real dragDX: dragging ? (dragTo.x - stageX) / mmScale - dragFrom.x : 0
    readonly property real dragDY: dragging ? (dragTo.y - stageY) / mmScale - dragFrom.y : 0
    // the fixture dragged: the others of the selection follow
    property int draggingId: -1
    /** Pressed on something that can be dragged, at $p (px) */
    function grab(p) {
        dragging = false
        pressedAt = dragTo = p
        dragFrom = Qt.point((p.x - stageX) / mmScale, (p.y - stageY) / mmScale)
    }
    /** The pointer at $p. @return whether it drags: a hand that trembles on a
     *  click doesn't */
    function pull(p) {
        dragTo = p
        dragging = dragging || Math.hypot(p.x - pressedAt.x, p.y - pressedAt.y) > 6
        return dragging
    }
    // near an edge of the plan, the rest of the stage comes
    DragScroll {
        scrolls: plan
        at: plan.dragTo
        running: plan.dragging
        onScrolled: (dx, dy) => {
            const right = plan.stageX + plan.stage.width * plan.mmScale - plan.width + plan.edge
            const bottom = plan.stageY + plan.stage.height * plan.mmScale - plan.height + plan.edge
            dx = dx > 0 ? Math.max(0, Math.min(dx, right)) : Math.min(0, Math.max(dx, plan.stageX - plan.edge))
            dy = dy > 0 ? Math.max(0, Math.min(dy, bottom)) : Math.min(0, Math.max(dy, plan.stageY - plan.edge))
            if (dx !== 0 || dy !== 0)
                plan.pan = Qt.point(plan.pan.x - dx, plan.pan.y - dy)
        }
    }

    /** Seen from the front, as the audience sees the rig: each fixture by how
     *  high it hangs, not by how far back. Moved up or down, its height
     *  changes. (The stage below: its items have no height) */
    property bool front: false
    onFrontChanged: {
        framed = null
        measuring = false
        resetView()
    }
    /** How high the front view goes (mm): a metre over the highest one */
    readonly property real sky: front ? Math.max(6000, 1000 + 1000 * Math.ceil((plan.fixtures || []).reduce((top, f) => Math.max(top, f.height || 0), 0) / 1000)) : 0
    /** The fixtures where this view has them: from the front, the one nearest
     *  to the audience over the others */
    readonly property var placed: !front ? plan.fixtures : Array.from(plan.fixtures || []).sort((a, b) => a.y - b.y)
                                                               .map(f => Object.assign({}, f, { y: sky - (f.height || 0), rotation: 0 }))

    /** Follow: a click or a drag on the stage picks the point the moving
     *  heads aim at; the fixtures aren't selected nor moved */
    property bool aiming: false
    /** The point they aim at ({ x, y } in mm), or null */
    property var target: null
    /** The fixtures aiming at it: a line from each one */
    property var aimedIds: []

    /** The fixtures that can't be picked: an object used as a set (id →
     *  true). Faded; a click, the rubber band, the lasso, the legend and a
     *  drag pass them by (a click on one does nothing). None by default */
    property var lockedIds: ({})
    readonly property bool anyLocked: {
        for (const id in lockedIds)
            return true
        return false
    }
    /** The fixture groups isolated (their names, in their order) and how
     *  many fixtures they hold: what the chip says by default, the same words
     *  on every plan (Patch, Programar) */
    property var lockGroups: []
    property int lockTotal: 0
    /** What the chip over the plan says while fixtures are locked (empty: no
     *  chip). Where it doesn't fit, the chip says lockName · lockCount when
     *  they are given (the name shortened in the middle, the count whole) */
    property string lockText: {
        const names = Array.from(plan.lockGroups || [])
        if (names.length === 1)
            return qsTr("Only the group “%1” · %n fixture(s)", "", plan.lockTotal).arg(names[0])
        if (names.length === 2)
            return qsTr("Only “%1” and “%2” · %n fixture(s)", "", plan.lockTotal).arg(names[0]).arg(names[1])
        if (names.length > 2)
            return qsTr("Only %1 groups · %n fixture(s)", "", plan.lockTotal).arg(names.length)
        return ""
    }
    property string lockName: Array.from(plan.lockGroups || []).join(" + ")
    property string lockCount: (plan.lockGroups || []).length > 0 ? qsTr("%n fixture(s)", "", plan.lockTotal) : ""
    /** A locked fixture at x, y of the plan: a click there does nothing (the
     *  pointer goes through it: a rubber band starts there, a drag moves the
     *  view) */
    function lockedAt(x, y) {
        if (!anyLocked)
            return false
        for (let i = 0; i < fixtureItems.count; i++) {
            const item = fixtureItems.itemAt(i)
            if (item !== null && item.locked && item.contains(item.mapFromItem(plan, x, y)))
                return true
        }
        return false
    }
    /** $ids without the locked fixtures, in their order */
    function pickable(ids) {
        const list = Array.from(ids || [])
        return anyLocked ? list.filter(id => lockedIds[id] !== true) : list
    }

    /** Fixtures picked, never a locked one: $ids with $mode ("replace",
     *  "add", "remove" or "toggle": planpick.js apply), once a click, a
     *  gesture or a type of the legend is done */
    signal pickRequested(var ids, string mode)
    /** move fixtures $ids by dx, dy (mm) */
    signal movedBy(var ids, real dx, real dy)
    /** Follow: the point picked on the stage (mm) */
    signal pointPicked(real x, real y)
    /** The × of the chip: unlock every fixture */
    signal unlockRequested()
    /** A right click on fixture $id (not locked) at $x, $y of the plan,
     *  without moving the view: its menu */
    signal contextRequested(int id, real x, real y)
    /** A click on the «Sumando» or «Quitando» chip: «Sumar» or «Quitar» off */
    signal pickModeOffRequested()
    /** Truss, screens... and the picture under them (Core.stage): dragged with
     *  «Move», not while locked; a click on an item asks for its settings */
    readonly property bool stageMoves: editable && !front && tool === "move" && !Core.stage.locked
    signal stageItemRequested(int id)
    /** Drawing a line over a distance that is known: from x, y, how long (mm) */
    property bool measuring: false
    signal measured(real x, real y, real length)

    /** The fixture (not locked) at $x, $y of the plan, the one on top; -1: none */
    function fixtureAt(x, y) {
        for (let i = fixtureItems.count - 1; i >= 0; i--) {
            const item = fixtureItems.itemAt(i)
            if (item !== null && !item.locked && item.contains(item.mapFromItem(plan, x, y)))
                return item.modelData.id
        }
        return -1
    }
    /** The fixture (not locked) nearest to $x, $y within Pick.nearRadius px
     *  of its centre; -1: none */
    function nearestAt(x, y) {
        let points = []
        for (const f of plan.placed || []) {
            if (lockedIds[f.id] !== true)
                points.push({ id: f.id, x: stageX + f.x * mmScale, y: stageY + f.y * mmScale })
        }
        return Pick.nearest(points, x, y, Pick.nearRadius)
    }

    /** While a rubber band, a lasso or a stroke is drawn: the selection it
     *  would make, its numbers on the fixtures; else null. The selection
     *  itself changes once, when it ends («Resaltar» never flickers, the
     *  channels and the FX aren't built again at every move) */
    property var preview: null
    /** What the fixtures show as selected: the preview while drawing */
    readonly property var shown: preview !== null ? preview : selection
    /** A finger held on a fixture opened its menu: the release that follows
     *  picks nothing */
    property bool heldMenu: false
    // (changed while a gesture is drawn: its preview made again at its next move)
    onSelectionChanged: bandArea.previewKey = ""

    /** «Encuadrar»: the view on the selection (none: on the fixtures that
     *  aren't locked when some are; else the whole stage), from half the
     *  size to 4 times; asked again with the view still there on the same
     *  fixtures, the whole stage */
    function frame() {
        let ids = pickable(selection)
        if (ids.length === 0 && anyLocked)
            ids = (plan.fixtures || []).filter(f => lockedIds[f.id] !== true).map(f => f.id)
        const which = ids.slice().sort((a, b) => a - b).join(",")
        if (framed !== null && zoom === framed.zoom && pan.x === framed.x && pan.y === framed.y && which === framed.ids) {
            framed = null
            resetView()
            return
        }
        const list = (plan.placed || []).filter(f => ids.indexOf(f.id) >= 0 && f.positioned)
        if (list.length === 0 || width <= 80 || height <= 80) {
            framed = null
            resetView()
            return
        }
        let x0 = Infinity, y0 = Infinity, x1 = -Infinity, y1 = -Infinity
        for (const f of list) {
            x0 = Math.min(x0, f.x); x1 = Math.max(x1, f.x)
            y0 = Math.min(y0, f.y); y1 = Math.max(y1, f.y)
        }
        const margin = 50
        // (px per mm the box needs to fit)
        const need = Math.min((width - 2 * margin) / Math.max(1, x1 - x0), (height - 2 * margin) / Math.max(1, y1 - y0))
        fittedBeforeSides = false
        zoom = Math.max(0.5, Math.min(4, need / Math.max(1e-6, fitScale)))
        const sc = fitScale * zoom
        pan = Qt.point(width / 2 - (x0 + x1) / 2 * sc - leftAt(sc),
                       height / 2 - (y0 + y1) / 2 * sc - topAt(sc))
        framed = { zoom: zoom, x: pan.x, y: pan.y, ids: which }
    }
    /** The view frame() made last and on which fixtures (null: none) */
    property var framed: null

    readonly property size stage: front ? Qt.size(Core.patch.stageSize.width, sky) : Core.patch.stageSize
    /** The «−» and «+» on each side of the stage: a metre less or more on
     *  that side (the Patch page) */
    property bool sideControls: editable && !front
    /** Core.patch.stageRoom: the room free of fixtures on each side (mm),
     *  the smallest and the largest stage */
    readonly property var room: sideControls ? Core.patch.stageRoom : ({})
    /** The room the controls of a side take outside the stage (px), and the
     *  margin of the stage in the plan */
    readonly property real sideBand: sideControls ? 32 : 0
    readonly property real edge: sideControls ? 36 : 20
    /** The bottom and the right of the legend alone (0: no legend) */
    readonly property real legendBottom: legend.visible ? legend.y + legend.height + 8 : 0
    readonly property real legendEnd: legend.visible ? legend.x + legend.width + 8 : 0
    /** The bottom and the right of the legend and the chip of the locked
     *  fixtures (0: neither): the stage goes below them or beside them, not
     *  under them (the chip under the legend stays left of where the stage
     *  is beside the legend alone: it doesn't move it) */
    readonly property real legendRoom: Math.max(legendBottom, lockChip.visible ? lockChip.y + lockChip.height + 8 : 0)
    readonly property real legendRight: Math.max(legendEnd, lockChip.visible && !chipUnderLegend ? lockChip.x + lockChip.width + 8 : 0)
    // the scale (px per mm) the whole stage fits in: the whole plan, below
    // the legend, beside it (with the controls of the sides between them)
    function fitBelowAt(bottom) {
        return Math.min((width - 2 * edge) / Math.max(1, stage.width),
                        (height - bottom - sideBand - edge) / Math.max(1, stage.height))
    }
    function fitBesideAt(right) {
        return Math.min((width - right - sideBand - edge) / Math.max(1, stage.width),
                        (height - 2 * edge) / Math.max(1, stage.height))
    }
    readonly property real fitFree: Math.min((width - 2 * edge) / Math.max(1, stage.width),
                                             (height - 2 * edge) / Math.max(1, stage.height))
    readonly property real fitBelow: fitBelowAt(legendRoom)
    readonly property real fitBeside: fitBesideAt(legendRight)
    /** The chip goes under the legend when the stage goes beside the legend
     *  (else beside it, at the top): the stage stays where it was (a long
     *  legend leaves room for it) */
    readonly property bool chipUnderLegend: legend.visible && fitBesideAt(legendEnd) > fitBelowAt(legendBottom)
    /** Under the legend, the chip goes as far as the legend, or up to the
     *  controls of the left side of the stage: where they are once the plan
     *  fits, or where they are now when the stage is further left (zoomed in,
     *  or a side grown while the view stays: it never covers a fixture) */
    readonly property real chipRoomUnderLegend: Math.max(legend.width, Math.min(leftAt(fitScale), stageX) - sideBand - 8 - lockChip.x)
    /** The lowest bottom (the rightmost right) of the legend and the chip
     *  where a control of a side at x, w (y, h) would meet them, else 4 */
    function cornerBottomAt(x, w) {
        let bottom = 4
        if (legend.visible && x < legendEnd && x + w > legend.x)
            bottom = Math.max(bottom, legendBottom)
        if (lockChip.visible && x < lockChip.x + lockChip.width + 8 && x + w > lockChip.x)
            bottom = Math.max(bottom, lockChip.y + lockChip.height + 8)
        return bottom
    }
    function cornerRightAt(y, h) {
        let right = 4
        if (legend.visible && y < legendBottom && y + h > legend.y)
            right = Math.max(right, legendEnd)
        if (lockChip.visible && y < lockChip.y + lockChip.height + 8 && y + h > lockChip.y)
            right = Math.max(right, lockChip.x + lockChip.width + 8)
        return right
    }
    /** Around the legend, where it is the bigger, unless that leaves the stage
     *  less than half its size (a long legend on a small plan: it goes over
     *  the stage, and folds) */
    readonly property bool aroundLegend: (legend.visible || lockChip.visible) && Math.max(fitBelow, fitBeside) >= fitFree / 2
    readonly property bool besideLegend: aroundLegend && fitBeside > fitBelow
    readonly property real fitScale: aroundLegend ? Math.max(1e-6, Math.min(fitFree, Math.max(fitBelow, fitBeside)))
                                                  : fitFree
    readonly property real mmScale: fitScale * zoom
    readonly property real stageX: leftAt(mmScale) + pan.x
    readonly property real stageY: topAt(mmScale) + pan.y
    /** Where the left of the stage is at $scale (px per mm), the view not
     *  moved: in the middle of the plan, or of the room beside the legend */
    function leftAt(scale) {
        const w = stage.width * scale
        return besideLegend ? legendRight + sideBand + (width - legendRight - sideBand - edge - w) / 2 : (width - w) / 2
    }
    /** Where the top of the stage is at $scale, the view not moved: in the
     *  middle, or below the legend when there is room for it */
    function topAt(scale) {
        const h = stage.height * scale
        if (besideLegend)
            return (height - h) / 2
        return Math.max((height - h) / 2, Math.min(legendRoom + sideBand, height - edge - h))
    }
    // a small plan: smaller fixtures (as big as 50 cm of the stage, from 45 %
    // on: room for a glyph that reads)
    readonly property real bodyScale: Math.max(0.45, Math.min(1, mmScale * 500 / 40))
    /** The glyph of each fixture: never below a size that reads */
    readonly property int glyphSize: Math.max(12, Math.round(20 * bodyScale))

    /** What each fixture shows, by id (live): for the items made since */
    property var states: ({})
    /** Each fixture gets what it shows, only if it changed: with hundreds
     *  of them most stay as they were */
    function showLive(list) {
        const seen = {}
        for (const s of list)
            seen[s.id] = s
        states = seen
        for (let i = 0; i < fixtureItems.count; i++) {
            const item = fixtureItems.itemAt(i)
            if (item)
                item.show(seen[item.modelData.id])
        }
    }

    /** The room of the name of each fixture, by id (px): up to the nearest
     *  fixture beside it, so the names don't run over each other */
    readonly property var labelRooms: {
        const list = plan.placed || []
        const s = plan.mmScale
        let rooms = {}
        for (let i = 0; i < list.length; i++) {
            let room = 90
            for (let j = 0; j < list.length; j++) {
                if (i !== j && Math.abs(list[j].y - list[i].y) * s < 16)
                    room = Math.min(room, Math.abs(list[j].x - list[i].x) * s)
            }
            rooms[list[i].id] = room
        }
        return rooms
    }

    function resetView() { zoom = 1; pan = Qt.point(0, 0) }

    /** Parte 2 · 6 (a row of the check of the setup): the fixtures $ids in
     *  sight. Nothing moves when they all are already; else the view goes
     *  to the middle of their box, the zoom kept unless they don't fit (then
     *  smaller, down to 50 %). $cover: the pixels of the right side of the
     *  plan under something (the panel of the check) */
    function reveal(ids, cover) {
        // (a plan just shown isn't laid out yet: once it is)
        if (!visible || width <= 80 || height <= 80) {
            pendingReveal = { ids: ids, cover: cover }
            return
        }
        pendingReveal = null
        const list = (plan.placed || []).filter(f => ids.indexOf(f.id) >= 0 && f.positioned)
        const room = width - Math.max(0, cover || 0)
        if (list.length === 0 || room <= 80)
            return
        let x0 = Infinity, y0 = Infinity, x1 = -Infinity, y1 = -Infinity
        for (const f of list) {
            x0 = Math.min(x0, f.x); x1 = Math.max(x1, f.x)
            y0 = Math.min(y0, f.y); y1 = Math.max(y1, f.y)
        }
        const margin = 40
        const s = mmScale
        if (stageX + x0 * s >= margin && stageX + x1 * s <= room - margin
                && stageY + y0 * s >= margin && stageY + y1 * s <= height - margin)
            return
        fittedBeforeSides = false
        // (px per mm the box needs to fit)
        const need = Math.min((room - 2 * margin) / Math.max(1, x1 - x0), (height - 2 * margin) / Math.max(1, y1 - y0))
        if (fitScale * zoom > need)
            zoom = Math.max(0.5, Math.min(zoom, need / Math.max(1e-6, fitScale)))
        const sc = fitScale * zoom
        pan = Qt.point(room / 2 - (x0 + x1) / 2 * sc - leftAt(sc),
                       height / 2 - (y0 + y1) / 2 * sc - topAt(sc))
    }
    /** What reveal() was asked for before the plan was laid out */
    property var pendingReveal: null
    function revealPending() {
        if (pendingReveal && visible && width > 80 && height > 80) {
            const asked = pendingReveal
            Qt.callLater(() => plan.reveal(asked.ids, asked.cover))
        }
    }
    onWidthChanged: revealPending()
    onHeightChanged: revealPending()
    onVisibleChanged: revealPending()

    // the controls of the sides: while one is under the pointer or pressed,
    // a step on a side doesn't fit the plan again (the fixtures stay where
    // they are on the screen, the control under the pointer); once they are
    // left, it fits again if it fitted before
    property int sidesHeld: 0
    property bool fittedBeforeSides: true
    property bool sidesResized: false
    function holdSide(on) {
        if (on) {
            if (sidesHeld === 0) {
                fittedBeforeSides = zoom === 1 && pan.x === 0 && pan.y === 0
                sidesResized = false
            }
            sidesHeld++
            return
        }
        sidesHeld = Math.max(0, sidesHeld - 1)
        if (sidesHeld === 0 && sidesResized && fittedBeforeSides)
            resetView()
    }
    /** $step metres more (or less, below 0) on a $side of the stage: the
     *  scale stays and the rest of the stage stays where it is on the
     *  screen, the strip appears (or goes) on that side */
    function resizeSide(side, step) {
        const s = mmScale, x0 = stageX, y0 = stageY
        const fitted = zoom === 1 && pan.x === 0 && pan.y === 0
        if (!Core.patch.resizeStageSide(side, step * 1000))
            return false
        // (no control held, a tap on a touch screen: the plan fits again)
        if (sidesHeld === 0 && fitted)
            return true
        const d = step * 1000 * s
        zoom = s / fitScale
        pan = Qt.point((side === "left" ? x0 - d : x0) - leftAt(s),
                       (side === "top" ? y0 - d : y0) - topAt(s))
        sidesResized = true
        return true
    }

    function zoomAt(px, py, factor) {
        // (zoomed by hand: the view stays so once the sides are left)
        fittedBeforeSides = false
        let mmX = (px - stageX) / mmScale, mmY = (py - stageY) / mmScale
        // from 50 % to 10 times, never the other way than asked: a side grown
        // or shrunk while the view stayed may have left the zoom beyond them
        const z = zoom * factor
        zoom = factor > 1 ? Math.max(zoom, Math.min(10, z)) : Math.min(zoom, Math.max(0.5, z))
        let s = fitScale * zoom
        pan = Qt.point(px - mmX * s - leftAt(s),
                       py - mmY * s - topAt(s))
    }

    /** The wheel at $x, $y: 15 % a notch, and a touchpad as far as it goes */
    function wheelAt(x, y, ev) { zoomAt(x, y, Math.pow(1.15, ev.angleDelta.y / 120)) }

    // a point inside a polygon (lasso)
    function inside(px, py, poly) {
        let hit = false
        for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
            let a = poly[i], b = poly[j]
            if ((a.y > py) !== (b.y > py) && px < (b.x - a.x) * (py - a.y) / (b.y - a.y) + a.x)
                hit = !hit
        }
        return hit
    }

    color: Theme.background
    border.color: Theme.warning
    border.width: programmed ? 1 : 0
    radius: Theme.radius
    clip: true

    Timer {
        interval: 100
        repeat: true
        running: plan.live && plan.visible
        triggeredOnStart: true
        onTriggered: plan.showLive(plan.programmed ? Core.programmer.previewStates() : Core.patch.liveStates())
    }
    onLiveChanged: if (!live) showLive([])

    // two fingers: the view zooms and moves with them
    PinchHandler {
        target: null
        property bool begun: false
        onActiveChanged: begun = false
        onScaleChanged: (delta) => plan.zoomAt(centroid.position.x, centroid.position.y, delta)
        // (the first one says where the fingers are, not how far they went)
        onTranslationChanged: (delta) => {
            if (begun)
                plan.pan = Qt.point(plan.pan.x + delta.x, plan.pan.y + delta.y)
            begun = true
        }
    }
    /** Two fingers on the plan: what the first one had started is given up
     *  (its MouseArea hidden, the only way to take a drag away from it) */
    readonly property bool twoFingers: finger1.active && finger2.active
    Item {
        anchors.fill: parent
        z: 27
        PointHandler { id: finger1; acceptedDevices: PointerDevice.TouchScreen }
        PointHandler { id: finger2; acceptedDevices: PointerDevice.TouchScreen }
    }

    // stage floor
    Rectangle {
        id: floor
        x: plan.stageX
        y: plan.stageY
        width: plan.stage.width * plan.mmScale
        height: plan.stage.height * plan.mmScale
        color: Theme.planGrid
        border.color: Theme.borderStrong
        radius: 4

        // the picture under it all (dim: the fixtures are read over it)
        Image {
            id: stagePicture
            readonly property var picture: Core.stage.picture
            objectName: "stagePicture"
            visible: !plan.front
            autoTransform: true
            source: !picture.file ? "" : String(picture.file).indexOf("file:") === 0 ? picture.file : "file:///" + picture.file
            x: (picture.x || 0) * plan.mmScale + pictureMouse.dragX
            y: (picture.y || 0) * plan.mmScale + pictureMouse.dragY
            width: (picture.width || 0) * plan.mmScale
            height: (picture.height || 0) * plan.mmScale
            sourceSize.width: 2048
            asynchronous: true
            opacity: 0.5
        }

        // one line per meter, and the grid fixtures snap to
        readonly property real gridStep: plan.snap > 0 && plan.snap * plan.mmScale >= 6 ? plan.snap : 1000
        Repeater {
            model: Math.floor(plan.stage.width / floor.gridStep)
            Rectangle {
                required property int index
                readonly property bool meter: Math.abs(((index + 1) * floor.gridStep) % 1000) < 1
                x: (index + 1) * floor.gridStep * plan.mmScale
                width: 1
                height: floor.height
                color: Theme.border
                opacity: meter ? 0.6 : 0.25
            }
        }
        Repeater {
            model: Math.floor(plan.stage.height / floor.gridStep)
            Rectangle {
                required property int index
                readonly property bool meter: Math.abs(((index + 1) * floor.gridStep) % 1000) < 1
                y: (index + 1) * floor.gridStep * plan.mmScale
                height: 1
                width: floor.width
                color: Theme.border
                opacity: meter ? 0.6 : 0.25
            }
        }
        // from the front: how high each metre is
        Repeater {
            model: plan.front && plan.mmScale * 1000 >= 14 ? plan.stage.height / 1000 - 1 : 0
            Text {
                required property int index
                x: 4
                y: floor.height - (index + 1) * 1000 * plan.mmScale - height
                text: (index + 1) + " m"
                color: Theme.textFaint
                font.pixelSize: 10
            }
        }

        Text {
            anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 6 }
            text: plan.front ? qsTr("FLOOR") : qsTr("AUDIENCE")
            color: Theme.textFaint
            font.pixelSize: 10
            font.letterSpacing: 2
        }
        Text {
            anchors { right: parent.right; top: parent.top; margins: 6 }
            text: (plan.stage.width / 1000).toLocaleString(Qt.locale(), 'f', 1) + " × "
                  + (plan.stage.height / 1000).toLocaleString(Qt.locale(), 'f', 1) + " m"
            color: Theme.textFaint
            font.pixelSize: 10
        }
    }

    // background: a click empties the selection (or picks the fixture
    // nearest to it), a drag draws a rubber band, a lasso or a stroke; the
    // right (or middle) button moves the view
    MouseArea {
        id: bandArea
        anchors.fill: parent
        enabled: !plan.twoFingers
        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
        property point start
        property point startPan
        property bool banding: false
        property bool panning: false
        /** The lasso or the stroke drawn ({ x, y }, a point every few px:
         *  a long lasso stays quick) and the box around it */
        property var path: []
        property real pathLeft: 0
        property real pathTop: 0
        property real pathRight: 0
        property real pathBottom: 0
        /** How far the pointer went from where it was pressed (px, the most) */
        property real travel: 0
        /** The stroke: the fixtures touched so far, in that order */
        property var touched: []
        /** What the rubber band or the lasso catches now, in its order, and
         *  what that was worked out from (asked again only when it changes) */
        property var caught: []
        property string caughtKey: ""
        /** What the preview shown was worked out from (made again only when
         *  it changes: not at every move) */
        property string previewKey: ""
        /** The fixtures that can be picked, where the gesture finds them on
         *  the plan: { id, x, y (its centre), left, top, right, bottom (its
         *  item) }, in the order of the plan's items. Once a gesture, again
         *  only when the view zooms or moves under it */
        property var spots: []
        property string spotsKey: ""

        function spotsNow() {
            const key = plan.stageX + "|" + plan.stageY + "|" + plan.mmScale + "|" + plan.bodyScale + "|" + fixtureItems.count
            if (key === spotsKey)
                return spots
            let list = []
            for (let i = 0; i < fixtureItems.count; i++) {
                const item = fixtureItems.itemAt(i)
                if (item === null || item.locked)
                    continue
                const f = item.modelData
                list.push({ id: f.id, x: plan.stageX + f.x * plan.mmScale, y: plan.stageY + f.y * plan.mmScale,
                            left: item.x, top: item.y, right: item.x + item.width, bottom: item.y + item.height })
            }
            spots = list
            spotsKey = key
            return list
        }
        /** The fixtures the gesture catches now (never a locked one), in its
         *  order: the rubber band the way it is drawn, the lasso by the
         *  reading order of the plan, the stroke as they were touched */
        function catchNow(ev) {
            if (plan.pickTool === "stroke")
                return touched.slice()
            const lasso = plan.pickTool === "lasso"
            let ids = []
            for (const s of spotsNow()) {
                // (the lasso: only inside the box around it, then around)
                const hit = lasso ? s.x >= pathLeft && s.x <= pathRight && s.y >= pathTop && s.y <= pathBottom
                                    && plan.inside(s.x, s.y, path)
                                  : s.x >= band.x && s.x <= band.x + band.width && s.y >= band.y && s.y <= band.y + band.height
                if (hit)
                    ids.push(s.id)
            }
            const s = lasso ? { columns: false, leftFirst: true, backFirst: true }
                            : Pick.sense(ev.x - start.x, ev.y - start.y)
            const key = ids.join(",") + "|" + s.columns + "|" + s.leftFirst + "|" + s.backFirst + "|" + plan.front
            if (key !== caughtKey) {
                caughtKey = key
                caught = ids.length > 1 ? Array.from(Core.patch.planOrder(ids, s.columns, s.leftFirst, s.backFirst, plan.front)) : ids
            }
            return caught
        }
        /** The fixtures along the stroke from $x0, $y0 to $x1, $y1 join it,
         *  in the order it passes them */
        function touchAlong(x0, y0, x1, y1) {
            let list = touched
            let grown = false
            for (const p of Pick.along(x0, y0, x1, y1, 4)) {
                const id = plan.touchedAt(p.x, p.y)
                if (id >= 0 && list.indexOf(id) < 0) {
                    if (!grown) {
                        list = list.slice()
                        grown = true
                    }
                    list.push(id)
                }
            }
            if (grown)
                touched = list
        }
        /** The gesture is over (done or given up): nothing drawn, no preview */
        function endGesture() {
            banding = false
            path = []
            touched = []
            caught = []
            caughtKey = ""
            previewKey = ""
            spots = []
            spotsKey = ""
            plan.preview = null
            lassoCanvas.requestPaint()
        }

        onPressed: (ev) => {
            plan.heldMenu = false
            // (another button pressed while one draws: that gesture given up)
            endGesture()
            start = Qt.point(ev.x, ev.y)
            travel = 0
            // the move tool moves the view with the left button too
            panning = ev.button !== Qt.LeftButton || plan.tool === "move"
            startPan = plan.pan
            path = [{ x: ev.x, y: ev.y }]
            pathLeft = ev.x; pathRight = ev.x
            pathTop = ev.y; pathBottom = ev.y
        }
        onPositionChanged: (ev) => {
            if (panning) {
                plan.pan = Qt.point(startPan.x + ev.x - start.x, startPan.y + ev.y - start.y)
                return
            }
            travel = Math.max(travel, Math.hypot(ev.x - start.x, ev.y - start.y))
            // (a finger held on a fixture: its menu is open)
            if (plan.heldMenu)
                return
            if (!banding && (Math.abs(ev.x - start.x) > 4 || Math.abs(ev.y - start.y) > 4)) {
                banding = true
                // (a stroke from the fixture it started on)
                if (plan.pickTool === "stroke")
                    touchAlong(start.x, start.y, start.x, start.y)
            }
            if (!banding)
                return
            if (plan.pickTool === "band") {
                band.x = Math.min(start.x, ev.x); band.y = Math.min(start.y, ev.y)
                band.width = Math.abs(ev.x - start.x); band.height = Math.abs(ev.y - start.y)
            } else {
                const last = path[path.length - 1]
                if (plan.pickTool === "stroke")
                    touchAlong(last.x, last.y, ev.x, ev.y)
                if (Math.abs(ev.x - last.x) + Math.abs(ev.y - last.y) >= 4) {
                    let p = path.slice()
                    p.push({ x: ev.x, y: ev.y })
                    path = p
                    pathLeft = Math.min(pathLeft, ev.x); pathRight = Math.max(pathRight, ev.x)
                    pathTop = Math.min(pathTop, ev.y); pathBottom = Math.max(pathBottom, ev.y)
                    lassoCanvas.requestPaint()
                }
            }
            // the numbers it would give, shown (made again only when what it
            // catches or the keys change); nothing picked yet
            const ids = catchNow(ev)
            const mode = Pick.modeOf(ev.modifiers, plan.pickMode, false)
            const key = (plan.pickTool === "stroke" ? ids.join(",") : caughtKey) + "|" + mode
            if (key !== previewKey) {
                previewKey = key
                plan.preview = Pick.apply(plan.selection, ids, mode)
            }
        }
        onReleased: (ev) => {
            if (panning) {
                panning = false
                const still = Math.abs(ev.x - start.x) < 4 && Math.abs(ev.y - start.y) < 4
                // a right click on a fixture (the view didn't move): its menu
                if (ev.button === Qt.RightButton && still) {
                    const id = plan.fixtureAt(ev.x, ev.y)
                    if (id >= 0) {
                        plan.pan = startPan
                        plan.contextRequested(id, ev.x, ev.y)
                    }
                    return
                }
                // a click on the empty stage with the move tool: nothing
                // selected (on a locked fixture: nothing happens)
                if (ev.button === Qt.LeftButton && still && !plan.lockedAt(ev.x, ev.y))
                    plan.pickRequested([], "replace")
                return
            }
            // (a finger held on a fixture opened its menu: nothing picked)
            if (plan.heldMenu) {
                plan.heldMenu = false
                endGesture()
                return
            }
            const ids = banding ? catchNow(ev) : []
            // (a finger that slid a little on a tap, over nothing: a tap
            // where it went down)
            const slid = banding && ids.length === 0 && travel <= Pick.nearRadius
            if (banding && !slid) {
                // once, all of it (a rubber band over nothing, alone: the
                // selection empty, as a click there)
                endGesture()
                plan.pickRequested(ids, Pick.modeOf(ev.modifiers, plan.pickMode, false))
                return
            }
            endGesture()
            const mode = Pick.modeOf(ev.modifiers, plan.pickMode, true)
            // a click: on a fixture (with the stroke the fixtures leave their
            // clicks to the stage), else the one nearest to it; on the empty
            // stage alone, the selection empty (on a locked fixture: nothing)
            let id = plan.pickTool === "stroke" && plan.tool !== "move" ? plan.fixtureAt(start.x, start.y) : -1
            if (id < 0 && plan.nearPick && !plan.lockedAt(start.x, start.y))
                id = plan.nearestAt(start.x, start.y)
            if (id >= 0)
                plan.pickRequested([id], mode)
            else if (mode === "replace" && !plan.lockedAt(start.x, start.y))
                plan.pickRequested([], "replace")
        }
        // (taken away by a second finger, a menu or the window: nothing picked)
        onCanceled: {
            panning = false
            endGesture()
        }
        onDoubleClicked: (ev) => { if (ev.button === Qt.RightButton || ev.button === Qt.MiddleButton) plan.resetView() }
        // (not in the middle of a gesture: what it has drawn is in pixels)
        onWheel: (ev) => { if (!pressed) plan.wheelAt(ev.x, ev.y, ev) }
    }

    // what a hand moves on the plan, over the stage and under the fixtures:
    // the picture, and each item of the stage
    component StageHand: MouseArea {
        property bool dragged: false
        /** How far it is dragged (px) */
        readonly property real dragX: dragged ? plan.dragDX * plan.mmScale : 0
        readonly property real dragY: dragged ? plan.dragDY * plan.mmScale : 0
        signal dropped(real dx, real dy)
        signal tapped()
        visible: !plan.twoFingers
        enabled: plan.stageMoves
        cursorShape: Qt.SizeAllCursor
        preventStealing: true
        onPressed: (ev) => { plan.grab(mapToItem(plan, ev.x, ev.y)); dragged = false }
        onPositionChanged: (ev) => dragged = plan.pull(mapToItem(plan, ev.x, ev.y))
        onReleased: {
            const dx = plan.dragDX, dy = plan.dragDY
            const moved = dragged
            reset()
            if (moved)
                dropped(dx, dy)
            else
                tapped()
        }
        function reset() { dragged = false; plan.dragging = false }
        onCanceled: reset()
        onWheel: (ev) => {
            const p = mapToItem(plan, ev.x, ev.y)
            plan.wheelAt(p.x, p.y, ev)
        }
    }
    StageHand {
        id: pictureMouse
        readonly property var picture: Core.stage.picture
        // (a picture that isn't on this computer: nothing to take)
        visible: !!picture.file && enabled && stagePicture.status === Image.Ready && !plan.twoFingers
        x: plan.stageX + (picture.x || 0) * plan.mmScale
        y: plan.stageY + (picture.y || 0) * plan.mmScale
        width: (picture.width || 0) * plan.mmScale
        height: (picture.height || 0) * plan.mmScale
        onDropped: (dx, dy) => Core.stage.movePicture(dx, dy)
        // (as a click on the empty stage)
        onTapped: if (!plan.lockedAt(plan.pressedAt.x, plan.pressedAt.y)) plan.pickRequested([], "replace")
    }
    Repeater {
        model: plan.front ? [] : Core.stage.items
        delegate: Item {
            id: thing
            required property var modelData
            readonly property string kind: modelData.kind
            objectName: "stageItem" + modelData.id
            width: Math.max(4, kind === "text" ? label.implicitWidth : modelData.width * plan.mmScale)
            height: Math.max(4, modelData.depth * plan.mmScale)
            x: plan.stageX + modelData.x * plan.mmScale - width / 2 + thingMouse.dragX
            y: plan.stageY + modelData.y * plan.mmScale - height / 2 + thingMouse.dragY
            rotation: modelData.rotation

            Rectangle {
                anchors.fill: parent
                visible: thing.kind !== "text"
                radius: 2
                color: Qt.alpha(thing.kind === "screen" ? Theme.accent : Theme.textDim, thing.kind === "truss" ? 0.12 : 0.25)
                border.color: thing.kind === "screen" ? Theme.accent : Theme.textDim
            }
            // the braces of a truss: one every half a metre
            Repeater {
                model: thing.kind === "truss" && thing.height >= 6 ? Math.min(200, Math.floor(thing.modelData.width / 500)) : 0
                Rectangle {
                    required property int index
                    readonly property real step: thing.width / Math.floor(thing.modelData.width / 500)
                    x: (index + 0.5) * step - width / 2
                    y: thing.height / 2
                    width: Math.hypot(step, thing.height)
                    height: 1
                    rotation: (index % 2 ? -1 : 1) * Math.atan2(thing.height, step) * 180 / Math.PI
                    color: Theme.textFaint
                }
            }
            // its name: never upside down
            Text {
                id: label
                anchors.centerIn: parent
                rotation: thing.modelData.rotation > 90 && thing.modelData.rotation <= 270 ? 180 : 0
                text: thing.modelData.name
                textFormat: Text.PlainText
                color: Theme.textDim
                style: Text.Outline
                styleColor: Theme.planGrid
                font.pixelSize: thing.kind === "text" ? Math.max(8, Math.min(200, Math.round(thing.height))) : Theme.fontSmall
            }
            StageHand {
                id: thingMouse
                anchors { fill: parent; margins: -4 }
                onDropped: (dx, dy) => {
                    const on = v => plan.snap > 0 ? Math.round(v / plan.snap) * plan.snap : v
                    Core.stage.change(thing.modelData.id, { x: on(thing.modelData.x + dx), y: on(thing.modelData.y + dy) })
                }
                onTapped: plan.stageItemRequested(thing.modelData.id)
            }
        }
    }

    /** The fixture (not locked) a stroke at $x, $y touches: under it (the
     *  one on top), or within 12 px of its centre (a small one is easy to
     *  cross); -1: none. Where the gesture found them (bandArea.spotsNow):
     *  a stroke asks every few px */
    function touchedAt(x, y) {
        const list = bandArea.spotsNow()
        for (let i = list.length - 1; i >= 0; i--) {
            const s = list[i]
            if (x >= s.left && x <= s.right && y >= s.top && y <= s.bottom)
                return s.id
        }
        return Pick.nearest(list, x, y, 12)
    }

    Rectangle {
        id: band
        visible: bandArea.banding && plan.pickTool === "band"
        color: Qt.alpha(Theme.accent, 0.15)
        border.color: Theme.accent
    }

    // a «−» or a «+» of a side of the stage: a click, a metre; held, it goes
    // on (a metre a tenth of a second). Its tooltip says what it does, or
    // why it can't
    component SideButton: Item {
        id: sideButton
        /** The plan (an inline component doesn't see its ids) */
        property Item view
        /** "left", "right", "top" (the back) or "bottom" (the front) */
        property string side
        /** 1: a metre more on that side, -1: a metre less */
        property int step: 1
        property bool can: true
        /** The most metres it can take (or give) now */
        property int most: 1
        property string tip
        readonly property bool pressed: button.pressed
        width: 22
        height: 22

        AppButton {
            id: button
            anchors.fill: parent
            flat: true
            implicitHeight: 22
            leftPadding: 0
            rightPadding: 0
            topPadding: 0
            bottomPadding: 0
            iconGlyph: sideButton.step > 0 ? Theme.iconPlus : Theme.iconMinus
            iconSize: 10
            enabled: sideButton.can
            Accessible.name: sideButton.tip
            // (held, the timer made the steps: also when the pointer slid off
            // the button and back, which stops the timer and starts it again)
            onPressed: holdSteps.stepped = false
            onClicked: if (!holdSteps.stepped) sideButton.view.resizeSide(sideButton.side, sideButton.step)
        }
        // held: from 0.3 s on, a metre a tenth of a second. A step that keeps
        // the program busy longer (the left or the back of a big rig, where
        // every fixture moves) is made up with the next one: a few metres at
        // once (up to a second of them)
        Timer {
            id: holdSteps
            interval: 100
            repeat: true
            running: button.pressed
            property double last: 0
            /** A step made since the button was pressed */
            property bool stepped: false
            onRunningChanged: if (running) last = Date.now() + 200
            onTriggered: {
                const now = Date.now()
                const due = Math.round((now - last) / 100)
                const n = Math.min(due, 10, sideButton.most)
                if (n < 1)
                    return
                last = n < due ? now : last + n * 100
                stepped = true
                sideButton.view.resizeSide(sideButton.side, sideButton.step * n)
            }
        }
        // (on the item, not the button: disabled, it says why. Its own tip:
        // what it says changes with a click, also before it shows)
        HoverHandler { id: sideHover }
        ToolTip {
            visible: sideHover.hovered
            delay: 500
            text: sideButton.tip
        }
    }

    // the «−» and «+» of a side, outside the stage in the middle of that
    // side, beyond the fixtures near it when there is room (and under them:
    // they never cover one). Under the pointer or pressed, it stays where it
    // is: the side moves away from it or under it (into the strip it adds,
    // never over a fixture), and the next click lands on it again
    component SideControl: Rectangle {
        id: control
        /** The plan (an inline component doesn't see its ids) */
        property Item view
        property string side
        /** Where it goes, outside that side of the stage */
        property real edgeX
        property real edgeY
        readonly property bool held: hover.hovered || minus.pressed || plus.pressed
        property real heldX
        property real heldY
        x: held ? heldX : edgeX
        y: held ? heldY : edgeY
        onEdgeXChanged: if (!held) heldX = edgeX
        onEdgeYChanged: if (!held) heldY = edgeY
        // (held from where it is now, never from where an earlier hold left
        // it: a hold that ends without the plan fitting again moves it, and
        // its edge may not change again)
        onHeldChanged: {
            heldX = edgeX
            heldY = edgeY
            view.holdSide(held)
        }
        Component.onCompleted: { heldX = edgeX; heldY = edgeY }
        Component.onDestruction: if (held) view.holdSide(false)
        HoverHandler { id: hover }

        readonly property bool across: side === "left" || side === "right"
        // the size of the stage that way, the room free of fixtures on that
        // side, the smallest and largest stage (mm)
        readonly property real size: across ? view.stage.width : view.stage.height
        readonly property real free: view.room[side] ?? 0
        readonly property real minimum: view.room.minimum ?? 1000
        readonly property real maximum: view.room.maximum ?? 200000
        readonly property bool canGrow: size + 1000 <= maximum + 0.5
        readonly property bool tooSmall: size - 1000 < minimum - 0.5
        // a fixture in the metre that would go, or on its inner edge
        readonly property bool blocked: free <= 1000
        // the most metres that side can take, and give: free of fixtures,
        // and the metre past the last one too (none is left on the edge)
        readonly property int growth: Math.floor((maximum - size + 0.5) / 1000)
        readonly property int shrink: Math.min(Math.floor((size - minimum + 0.5) / 1000), Math.ceil(free / 1000) - 1)
        /** How far from the stage it goes (px): beyond the fixture nearest
         *  that side (its body, and its name below it at the front) */
        readonly property real gap: {
            const reach = 24 * view.bodyScale + (side === "bottom" && view.labels !== "none" ? 16 : 0)
            return 6 + Math.max(0, reach - free * view.mmScale)
        }
        width: across ? 26 : 48
        height: across ? 48 : 26
        radius: Theme.radiusSmall
        color: Qt.alpha(Theme.surface, 0.94)
        border.color: Theme.border

        function addTip() {
            switch (side) {
            case "left": return qsTr("Add 1 m on the left")
            case "right": return qsTr("Add 1 m on the right")
            case "top": return qsTr("Add 1 m at the back of the stage")
            default: return qsTr("Add 1 m at the front, on the audience side")
            }
        }
        function removeTip() {
            switch (side) {
            case "left": return qsTr("Remove 1 m on the left")
            case "right": return qsTr("Remove 1 m on the right")
            case "top": return qsTr("Remove 1 m at the back of the stage")
            default: return qsTr("Remove 1 m at the front, on the audience side")
            }
        }

        // (a click on it, or on a button that can't, doesn't reach the plan
        // under it: the selection stays; the wheel still zooms)
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
        }

        // + above − on the left and the right; − before + at the back and the front
        SideButton {
            id: minus
            x: 2
            y: control.across ? 24 : 2
            view: control.view
            side: control.side
            step: -1
            can: !control.tooSmall && !control.blocked
            most: control.shrink
            tip: control.tooSmall ? qsTr("The stage can't be smaller than %1 m").arg(control.minimum / 1000)
               : control.blocked ? qsTr("There is a fixture within 1 m of this side: move it first")
               : control.removeTip()
        }
        SideButton {
            id: plus
            x: control.across ? 2 : 24
            y: 2
            view: control.view
            side: control.side
            step: 1
            can: control.canGrow
            most: control.growth
            tip: control.canGrow ? control.addTip() : qsTr("The stage can't be larger than %1 m").arg(control.maximum / 1000)
        }
    }

    Loader {
        anchors.fill: parent
        active: plan.sideControls
        sourceComponent: Item {
            // (where the stage leaves no room, they stay inside the plan, and
            // off the legend and the chip of the locked fixtures)
            SideControl {
                view: plan
                side: "top"
                readonly property real limit: plan.cornerBottomAt(edgeX, width)
                edgeX: plan.stageX + floor.width / 2 - width / 2
                edgeY: Math.max(Math.min(limit, plan.stageY - 6 - height), plan.stageY - gap - height)
            }
            SideControl {
                view: plan
                side: "bottom"
                edgeX: plan.stageX + floor.width / 2 - width / 2
                edgeY: Math.min(Math.max(plan.height - 4 - height, plan.stageY + floor.height + 6),
                                plan.stageY + floor.height + gap)
            }
            SideControl {
                view: plan
                side: "left"
                readonly property real limit: plan.cornerRightAt(edgeY, height)
                edgeX: Math.max(Math.min(limit, plan.stageX - 6 - width), plan.stageX - gap - width)
                edgeY: plan.stageY + floor.height / 2 - height / 2
            }
            SideControl {
                view: plan
                side: "right"
                edgeX: Math.min(Math.max(plan.width - 4 - width, plan.stageX + floor.width + 6),
                                plan.stageX + floor.width + gap)
                edgeY: plan.stageY + floor.height / 2 - height / 2
            }
        }
    }
    Canvas {
        id: lassoCanvas
        anchors.fill: parent
        z: 20
        onPaint: {
            let ctx = getContext("2d")
            ctx.reset()
            let path = bandArea.path
            if (!bandArea.banding || plan.pickTool === "band" || path.length < 2)
                return
            // the lasso closed around them; the stroke a line across them
            const lasso = plan.pickTool === "lasso"
            ctx.fillStyle = Qt.alpha(Theme.accent, 0.15)
            ctx.strokeStyle = lasso ? Theme.accent : Qt.alpha(Theme.accent, 0.7)
            ctx.lineWidth = lasso ? 1.5 : 4
            ctx.lineCap = "round"
            ctx.lineJoin = "round"
            ctx.beginPath()
            ctx.moveTo(path[0].x, path[0].y)
            for (let i = 1; i < path.length; i++)
                ctx.lineTo(path[i].x, path[i].y)
            if (lasso) {
                ctx.closePath()
                ctx.fill()
            }
            ctx.stroke()
        }
    }

    // a finger held on a fixture: its menu, as a right click (only a touch
    // screen: a slow click of the mouse opens nothing). Over the fixtures, it
    // only watches: the press still goes to them or to the stage below
    Item {
        anchors.fill: parent
        z: 26
        // (Follow aims with the finger)
        enabled: !plan.aiming && !plan.twoFingers
        TapHandler {
            acceptedDevices: PointerDevice.TouchScreen
            gesturePolicy: TapHandler.DragThreshold
            onLongPressed: {
                const p = point.position
                let id = plan.fixtureAt(p.x, p.y)
                // (beside one: that one, as a tap there picks it)
                if (id < 0 && plan.nearPick && !plan.lockedAt(p.x, p.y))
                    id = plan.nearestAt(p.x, p.y)
                if (id < 0)
                    return
                // (what the finger started is given up; its release picks nothing)
                plan.heldMenu = true
                bandArea.endGesture()
                plan.contextRequested(id, p.x, p.y)
            }
        }
    }

    Repeater {
        id: fixtureItems
        model: plan.placed

        delegate: Item {
            id: fxItem
            required property var modelData
            // (while a gesture is drawn: the numbers it would give)
            readonly property int selectionIndex: plan.shown.indexOf(modelData.id)
            readonly property bool selected: selectionIndex >= 0
            // locked: faded (its name too) and below the others; the pointer
            // goes through it to the stage
            readonly property bool locked: plan.lockedIds[modelData.id] === true
            opacity: locked ? 0.28 : 1
            property var liveState: undefined
            property string liveKey: ""
            function show(state) {
                const key = state === undefined ? "" : [state.dimmer.toFixed(3), state.colors.join(), state.strobe,
                                                        state.gobo, state.goboImage].join("|")
                if (key === liveKey)
                    return
                liveKey = key
                liveState = state
            }
            Component.onCompleted: show(plan.states[modelData.id])
            readonly property bool lit: plan.live && liveState !== undefined
            // live and giving light: its colours; dark, it shows its kind
            readonly property bool shining: lit && liveState.dimmer > 0.02
            // the colour of its type (the glyph, the edge of its body)
            readonly property color typeColor: Theme.fixtureTypeColor(modelData.colorIndex)
            readonly property int heads: modelData.heads || 1
            // its heads as a row of cells (a bar, a matrix; not a generic
            // dimmer standing in for one CO2 jet with two channels)
            readonly property bool bar: !!modelData.cells

            // a bar: its real length, at least a few pixels per head
            readonly property real barLength: Math.max(heads * 6, (modelData.width > 0 ? modelData.width : heads * 100) * plan.mmScale)
            readonly property real barThickness: Math.max(4, Math.min(22, barLength / heads))
            // the shape chosen in the plan: round, square or a rectangle
            readonly property string shape: modelData.shape || "round"
            readonly property real bodyWidth: bar ? barLength : (shape === "rectangle" ? 58 : 40) * plan.bodyScale
            readonly property real bodyHeight: bar ? barThickness : (shape === "rectangle" ? 30 : 40) * plan.bodyScale
            readonly property real angle: (modelData.rotation || 0) * Math.PI / 180
            // bounding box of the turned body
            width: Math.abs(bodyWidth * Math.cos(angle)) + Math.abs(bodyHeight * Math.sin(angle))
            height: Math.abs(bodyWidth * Math.sin(angle)) + Math.abs(bodyHeight * Math.cos(angle))
            // the other fixtures of the selection follow the one dragged
            readonly property bool dragged: plan.draggingId === modelData.id
            readonly property bool moved: dragged || plan.draggingId >= 0 && selected && !locked
            x: plan.stageX + (modelData.x + (moved ? plan.dragDX : 0)) * plan.mmScale - width / 2
            y: plan.stageY + (modelData.y + (moved ? plan.dragDY : 0)) * plan.mmScale - height / 2
            z: dragged ? 10 : (selected ? 2 : (locked ? 0.5 : 1))

            // the light it gives, live
            Rectangle {
                anchors.centerIn: parent
                visible: fxItem.lit && !fxItem.bar && fxItem.liveState.dimmer > 0.02
                width: (40 + 26 * (fxItem.lit ? fxItem.liveState.dimmer : 0)) * plan.bodyScale
                height: width
                radius: width / 2
                color: fxItem.lit ? fxItem.liveState.colors[0] : "transparent"
                opacity: 0.35
            }

            Item {
                id: body
                anchors.centerIn: parent
                width: fxItem.bodyWidth
                height: fxItem.bodyHeight
                rotation: fxItem.modelData.rotation || 0

                // one fixture: a circle, a square or a rectangle
                Rectangle {
                    visible: !fxItem.bar
                    anchors.fill: parent
                    radius: fxItem.shape === "round" ? width / 2 : 5
                    color: fxItem.lit ? fxItem.liveState.colors[0]
                                      : (fxItem.selected ? Theme.accentFill : Theme.surfaceRaised)
                    border.color: fxItem.selected ? Qt.lighter(Theme.accent, 1.4)
                                                  : (fxItem.shining ? Theme.borderStrong : fxItem.typeColor)
                    border.width: fxItem.selected ? 3 : 2
                }
                // several heads: a row of cells, pixel 1 on the left
                Rectangle {
                    visible: fxItem.bar
                    anchors.fill: parent
                    radius: 3
                    color: Theme.surfaceRaised
                    border.color: fxItem.selected ? Qt.lighter(Theme.accent, 1.4) : fxItem.typeColor
                    border.width: fxItem.selected ? 2 : (body.height > 8 ? 1 : 0)
                    Row {
                        id: cells
                        anchors { fill: parent; margins: body.height > 8 ? 2 : 0 }
                        Repeater {
                            model: fxItem.bar ? fxItem.heads : 0
                            Rectangle {
                                required property int index
                                width: cells.width / fxItem.heads
                                height: cells.height
                                color: fxItem.lit && fxItem.liveState.colors[index] !== undefined ? fxItem.liveState.colors[index]
                                     : (fxItem.selected ? Qt.alpha(Theme.accent, 0.6) : Theme.planLine)
                                border.color: Theme.planGrid
                                border.width: width > 5 ? 1 : 0
                            }
                        }
                    }
                }
            }

            // one of those NEXT / PREV goes through, not the one taken now
            Rectangle {
                anchors.centerIn: parent
                visible: !fxItem.selected && plan.marked.indexOf(fxItem.modelData.id) >= 0
                width: fxItem.bodyWidth + 10
                height: fxItem.bodyHeight + 10
                rotation: body.rotation
                radius: fxItem.bar || fxItem.shape !== "round" ? 6 : width / 2
                color: "transparent"
                border.color: Theme.readable(Theme.accent, Theme.plan)
                border.width: 2
            }

            // strobe: it flashes
            Rectangle {
                id: flash
                anchors.centerIn: parent
                width: fxItem.bodyWidth + 8
                height: fxItem.bodyHeight + 8
                rotation: body.rotation
                radius: fxItem.bar || fxItem.shape !== "round" ? 5 : width / 2
                color: "white"
                opacity: 0
                visible: fxItem.lit && fxItem.liveState.strobe
                SequentialAnimation on opacity {
                    running: flash.visible
                    loops: Animation.Infinite
                    NumberAnimation { to: 0.85; duration: 40 }
                    NumberAnimation { to: 0; duration: 110 }
                }
            }

            // what it is (its kind), in the colour of its type
            IconLabel {
                anchors.centerIn: parent
                visible: !fxItem.bar && !fxItem.selected && !fxItem.shining
                icon: Theme.kindIcon(fxItem.modelData.kind)
                size: plan.glyphSize
                color: fxItem.typeColor
            }
            // a row of cells: its glyph beside them, smaller (an LED bar's
            // cells say it, unless an icon was chosen for it)
            Rectangle {
                visible: fxItem.bar && !fxItem.selected && !fxItem.shining
                         && (fxItem.modelData.kind !== "ledbar" || !!fxItem.modelData.icon)
                anchors { right: parent.left; rightMargin: 2; verticalCenter: parent.verticalCenter }
                width: badgeGlyph.size + 6
                height: width
                radius: width / 2
                color: Theme.surfaceRaised
                IconLabel {
                    id: badgeGlyph
                    anchors.centerIn: parent
                    icon: Theme.kindIcon(fxItem.modelData.kind)
                    size: Math.max(10, Math.round(plan.glyphSize * 0.7))
                    color: fxItem.typeColor
                }
            }
            // protected from the grand master: an anchor hanging out of its
            // bottom left (a bar: at its right end, its glyph is on the left).
            // Smaller with the plan, and under the marks that matter more on
            // a small body: the selection index, the shield, the lock
            Rectangle {
                visible: !!fxItem.modelData.gmProtected
                anchors.right: fxItem.bar ? undefined : parent.left
                anchors.rightMargin: -Math.round(width / 3)
                anchors.bottom: fxItem.bar ? undefined : parent.bottom
                anchors.left: fxItem.bar ? parent.right : undefined
                anchors.leftMargin: 2
                anchors.verticalCenter: fxItem.bar ? parent.verticalCenter : undefined
                width: Math.max(13, Math.round(18 * plan.bodyScale))
                height: width
                radius: width / 2
                color: Theme.plan
                border.color: Theme.readable(Theme.accent, Theme.plan)
                border.width: 1
                IconLabel {
                    anchors.centerIn: parent
                    icon: Theme.iconAnchor
                    size: Math.round(parent.width / 2)
                    color: Theme.readable(Theme.accent, Theme.plan)
                }
                HoverHandler { id: anchorHover }
                ToolTip.text: qsTr("Protected from the grand master: it doesn't go down with it")
                ToolTip.visible: anchorHover.hovered
                ToolTip.delay: 500
            }
            // selection index: effects and fans follow this order
            Rectangle {
                anchors.centerIn: parent
                visible: fxItem.selected
                width: indexText.implicitWidth + 10
                height: 20
                radius: 10
                color: fxItem.lit || fxItem.bar ? Qt.alpha("black", 0.6) : "transparent"
                Text {
                    id: indexText
                    anchors.centerIn: parent
                    text: fxItem.selectionIndex + 1
                    color: fxItem.lit || fxItem.bar ? Theme.textOnShade : Theme.accentText
                    font.pixelSize: fxItem.bar || plan.bodyScale < 0.8 ? Theme.fontSmall : Theme.fontLarge
                    font.weight: Font.Bold
                }
            }
            // a protected special effect: a shield at its top left, red while
            // the effects are armed, glowing while it fires
            Rectangle {
                id: shieldBadge
                visible: !!fxItem.modelData.protected
                readonly property bool armed: Core.safety.armed
                // (read only on a protected one: the others never fire)
                readonly property bool firing: {
                    if (!fxItem.modelData.protected)
                        return false
                    const list = Core.safety.firing
                    for (let i = 0; i < list.length; i++)
                        if (list[i].id === fxItem.modelData.id)
                            return true
                    return false
                }
                anchors { left: parent.left; top: parent.top; margins: -6 }
                width: 18; height: 18; radius: 9
                color: armed ? Theme.danger : Theme.plan
                border.color: firing ? Theme.warning : (armed ? Theme.danger : Theme.borderStrong)
                border.width: firing ? 2 : 1
                IconLabel {
                    anchors.centerIn: parent
                    icon: Theme.iconShield
                    size: 10
                    color: shieldBadge.armed ? Theme.textOn(Theme.danger) : Theme.textDim
                }
                // (a glow that pulses while it fires)
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width + 8; height: width; radius: width / 2
                    color: "transparent"
                    border.color: Theme.warning
                    border.width: 2
                    visible: shieldBadge.firing
                    SequentialAnimation on opacity {
                        running: shieldBadge.firing
                        loops: Animation.Infinite
                        NumberAnimation { from: 1; to: 0.2; duration: 300 }
                        NumberAnimation { from: 0.2; to: 1; duration: 300 }
                    }
                }
            }
            // parked: a lock at its top right; held still, in another colour
            Rectangle {
                id: lockBadge
                objectName: "lockBadge"
                readonly property bool parked: plan.parked[fxItem.modelData.id] !== undefined
                readonly property bool held: !parked && plan.heldIds.includes(fxItem.modelData.id)
                visible: parked || held
                anchors { right: parent.right; top: parent.top; margins: -6 }
                width: 18; height: 18; radius: 9
                color: Theme.plan
                border.color: held ? Theme.accent : Theme.warning
                border.width: 1
                IconLabel {
                    anchors.centerIn: parent
                    icon: Theme.iconLock
                    size: 9
                    color: lockBadge.held ? Theme.readable(Theme.accent, Theme.plan) : Theme.warning
                }
                HoverHandler { id: lockHover }
                ToolTip.text: qsTr("Held: the movements don't move it")
                ToolTip.visible: held && lockHover.hovered
                ToolTip.delay: 500
            }
            // Parte 2 · 1: its definition is missing: a warning at its bottom
            // right (no gobo there: it has none); the tooltip says the model
            // the show saved it with
            Rectangle {
                visible: !!fxItem.modelData.standIn
                anchors { right: parent.right; bottom: parent.bottom; margins: -6 }
                width: 18; height: 18; radius: 9
                color: Theme.plan
                border.color: Theme.warning
                border.width: 1
                IconLabel {
                    anchors.centerIn: parent
                    icon: Theme.iconWarning
                    size: 9
                    color: Theme.readable(Theme.warning, Theme.plan)
                }
                HoverHandler { id: standInHover }
                ToolTip.text: qsTr("Its definition is missing: %1 · mode %2")
                              .arg(fxItem.modelData.manufacturer + " " + fxItem.modelData.model).arg(fxItem.modelData.mode)
                ToolTip.visible: standInHover.hovered
                ToolTip.delay: 500
            }
            // gobo
            Rectangle {
                visible: fxItem.lit && fxItem.liveState.gobo.length > 0 && fxItem.liveState.dimmer > 0.02
                anchors { right: parent.right; bottom: parent.bottom; margins: -6 }
                width: 20; height: 20; radius: 10
                color: Theme.plan
                border.color: Theme.borderStrong
                Image {
                    anchors { fill: parent; margins: 2 }
                    visible: fxItem.lit && fxItem.liveState.goboImage.length > 0
                    source: fxItem.lit ? fxItem.liveState.goboImage : ""
                    sourceSize: Qt.size(32, 32)
                    fillMode: Image.PreserveAspectFit
                }
                Text {
                    anchors.centerIn: parent
                    visible: fxItem.lit && fxItem.liveState.goboImage.length === 0
                    text: "G"
                    color: Theme.text
                    font.pixelSize: 10
                    font.weight: Font.Bold
                }
            }

            // a moving head: the way it faces (where its pan is in the middle),
            // on the edge of its body. Small, a notch on the edge: the chevron
            // would cover its glyph
            Item {
                id: facing
                visible: !!fxItem.modelData.aimable && !fxItem.bar && !plan.front
                anchors.centerIn: parent
                width: fxItem.bodyWidth
                height: fxItem.bodyHeight
                rotation: fxItem.modelData.rotation || 0
                readonly property bool small: height < 30
                IconLabel {
                    visible: !facing.small
                    anchors { bottom: parent.bottom; bottomMargin: 1; horizontalCenter: parent.horizontalCenter }
                    icon: Theme.iconChevronDown
                    size: 10
                    color: fxItem.selected ? Theme.accentText : Theme.textDim
                }
                Rectangle {
                    visible: facing.small
                    width: 6
                    height: 6
                    rotation: 45
                    x: (facing.width - width) / 2
                    y: facing.height - height / 2 - 1
                    color: fxItem.selected ? Theme.accentText : Theme.textDim
                }
            }

            // its label (its name, its number, its address...: plan.labels).
            // Too close to the next one: none, zoom in to read it (a short
            // one, a number, still where it fits whole)
            Text {
                id: labelText
                anchors { top: parent.bottom; topMargin: 2; horizontalCenter: parent.horizontalCenter }
                width: fxItem.bar ? Math.max(90, parent.width) : Math.min(90, (plan.labelRooms[fxItem.modelData.id] ?? 90) - 6)
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                text: Pick.label(fxItem.modelData, plan.labels)
                color: fxItem.selected ? Theme.text : Theme.textDim
                font.pixelSize: 10
                visible: text.length > 0
                         && (fxItem.bar ? plan.zoom >= 1.5 || fxItem.selected : width >= Math.min(26, implicitWidth))
            }

            MouseArea {
                id: dragArea
                anchors.fill: parent
                visible: !plan.twoFingers
                readonly property bool moving: plan.editable && plan.tool === "move"
                // (a stroke starts on a fixture too: the stage below takes the
                // press, and the click)
                enabled: !fxItem.locked && (moving || plan.pickTool !== "stroke")
                cursorShape: moving ? Qt.SizeAllCursor : Qt.PointingHandCursor
                preventStealing: moving
                onPressed: (ev) => {
                    plan.heldMenu = false
                    plan.grab(mapToItem(plan, ev.x, ev.y))
                }
                // the move tool takes the fixture into the selection (not on
                // the press: a second finger may come)
                function take() {
                    if (moving && !fxItem.selected)
                        plan.pickRequested([fxItem.modelData.id], "replace")
                }
                onPositionChanged: (ev) => {
                    // (a finger held on it opened its menu: it stays where it is)
                    if (moving && !plan.heldMenu && plan.pull(mapToItem(plan, ev.x, ev.y))) {
                        take()
                        plan.draggingId = fxItem.modelData.id
                    }
                }
                onClicked: (ev) => {
                    // (a finger held on it opened its menu: nothing picked)
                    if (plan.heldMenu) {
                        plan.heldMenu = false
                        return
                    }
                    if (moving)
                        take()
                    else
                        plan.pickRequested([fxItem.modelData.id], Pick.modeOf(ev.modifiers, plan.pickMode, true))
                }
                // (taken away by a second finger or the window: it goes back)
                onCanceled: letGo()
                onReleased: {
                    const dx = plan.dragDX, dy = plan.dragDY
                    const dragged = fxItem.dragged
                    letGo()
                    // (its menu open by a finger held: the finger's slide moves nothing)
                    if (dragged && !plan.heldMenu && (Math.abs(dx) > 0.5 || Math.abs(dy) > 0.5)) {
                        // the whole selection moves (this fixture alone if it
                        // isn't in it), never a locked fixture
                        let ids = fxItem.selected ? plan.pickable(plan.selection) : [fxItem.modelData.id]
                        plan.movedBy(ids, dx, dy)
                    }
                }
                function letGo() {
                    plan.draggingId = -1
                    plan.dragging = false
                }
                onWheel: (ev) => {
                    let p = mapToItem(plan, ev.x, ev.y)
                    plan.wheelAt(p.x, p.y, ev)
                }
            }
        }
    }

    // Follow: a line from each head to the point, and the point
    Canvas {
        id: aimCanvas
        anchors.fill: parent
        z: 15
        visible: plan.target !== null && plan.target !== undefined
        onPaint: {
            let ctx = getContext("2d")
            ctx.reset()
            if (!visible)
                return
            let tx = plan.stageX + plan.target.x * plan.mmScale
            let ty = plan.stageY + plan.target.y * plan.mmScale
            ctx.strokeStyle = Theme.warning
            ctx.globalAlpha = 0.7
            ctx.lineWidth = 1.5
            ctx.setLineDash([4, 3])
            for (let f of plan.fixtures) {
                if (plan.aimedIds.indexOf(f.id) < 0)
                    continue
                ctx.beginPath()
                ctx.moveTo(plan.stageX + f.x * plan.mmScale, plan.stageY + f.y * plan.mmScale)
                ctx.lineTo(tx, ty)
                ctx.stroke()
            }
        }
        Connections {
            target: plan
            function onTargetChanged() { aimCanvas.requestPaint() }
            function onAimedIdsChanged() { aimCanvas.requestPaint() }
            function onFixturesChanged() { aimCanvas.requestPaint() }
            function onStageXChanged() { aimCanvas.requestPaint() }
            function onStageYChanged() { aimCanvas.requestPaint() }
            function onMmScaleChanged() { aimCanvas.requestPaint() }
        }
        onVisibleChanged: requestPaint()
    }
    IconLabel {
        visible: aimCanvas.visible
        z: 16
        icon: Theme.iconTarget
        size: 22
        color: Theme.warning
        x: plan.stageX + (visible ? plan.target.x : 0) * plan.mmScale - width / 2
        y: plan.stageY + (visible ? plan.target.y : 0) * plan.mmScale - height / 2
    }
    // picking the point: the left button, on the stage; the right one still moves the view
    MouseArea {
        anchors.fill: parent
        z: 25
        visible: plan.aiming && !plan.twoFingers
        acceptedButtons: Qt.LeftButton
        cursorShape: Qt.CrossCursor
        preventStealing: true
        function pick(ev) {
            let x = Math.max(0, Math.min(plan.stage.width, (ev.x - plan.stageX) / plan.mmScale))
            let y = Math.max(0, Math.min(plan.stage.height, (ev.y - plan.stageY) / plan.mmScale))
            plan.pointPicked(x, y)
        }
        onPressed: (ev) => pick(ev)
        onPositionChanged: (ev) => { if (pressed) pick(ev) }
        onWheel: (ev) => plan.wheelAt(ev.x, ev.y, ev)
    }

    // the line over a distance that is known (the scale of the picture)
    MouseArea {
        id: ruler
        objectName: "ruler"
        property point from
        property point to
        anchors.fill: parent
        z: 25
        visible: plan.measuring && !plan.twoFingers
        cursorShape: Qt.CrossCursor
        preventStealing: true
        onPressed: (ev) => { from = Qt.point(ev.x, ev.y); to = from }
        onPositionChanged: (ev) => to = Qt.point(ev.x, ev.y)
        onReleased: {
            const length = Math.hypot(to.x - from.x, to.y - from.y)
            // (a tap: no line)
            if (length > 8)
                plan.measured((from.x - plan.stageX) / plan.mmScale, (from.y - plan.stageY) / plan.mmScale, length / plan.mmScale)
        }
        onWheel: (ev) => { if (!pressed) plan.wheelAt(ev.x, ev.y, ev) }
        Rectangle {
            visible: ruler.pressed
            x: ruler.from.x
            y: ruler.from.y - 1
            width: Math.hypot(ruler.to.x - ruler.from.x, ruler.to.y - ruler.from.y)
            height: 2
            transformOrigin: Item.Left
            rotation: Math.atan2(ruler.to.y - ruler.from.y, ruler.to.x - ruler.from.x) * 180 / Math.PI
            color: Theme.warning
        }
    }

    // zoom
    Row {
        anchors { left: parent.left; bottom: parent.bottom; margins: 8 }
        spacing: 4
        z: 30
        AppButton { iconGlyph: Theme.iconZoomOut; flat: true; implicitHeight: 26; implicitWidth: 30; onClicked: plan.zoomAt(plan.width / 2, plan.height / 2, 1 / 1.25) }
        AppButton { iconGlyph: Theme.iconZoomIn; flat: true; implicitHeight: 26; implicitWidth: 30; onClicked: plan.zoomAt(plan.width / 2, plan.height / 2, 1.25) }
        // «Encuadrar»: the selection (or the fixtures not locked) in sight;
        // again, the whole stage
        AppButton {
            iconGlyph: Theme.iconExpand
            flat: true
            implicitHeight: 26
            implicitWidth: 30
            Accessible.name: qsTr("Frame")
            ToolTip.text: qsTr("Frame: the selection in sight (none: the isolated group or the whole stage). Again: the whole stage")
            ToolTip.visible: hovered
            ToolTip.delay: 500
            onClicked: plan.frame()
        }
        // (Follow picks its point on the floor: from above)
        AppButton {
            objectName: "frontButton"
            visible: !plan.aiming
            text: plan.width < 480 ? "" : qsTr("From the front")
            iconGlyph: Theme.iconEye
            flat: true
            highlighted: plan.front
            implicitHeight: 26
            Accessible.name: qsTr("From the front")
            ToolTip.text: Theme.labelled(text.length > 0 ? "" : qsTr("From the front"),
                                         qsTr("As the audience sees the rig: each fixture by how high it hangs. In the Patch, «Move» also takes them up and down"))
            ToolTip.visible: hovered
            ToolTip.delay: 500
            onClicked: plan.front = !plan.front
        }
        // «Sumar» or «Quitar» on: said where the eyes are; a click on it
        // turns it off (and never reaches the stage under it)
        Rectangle {
            visible: plan.pickMode === "add" || plan.pickMode === "remove"
            anchors.verticalCenter: parent.verticalCenter
            width: modeText.implicitWidth + 16
            height: 22
            radius: 11
            color: modeMouse.containsMouse ? Theme.surfaceHover : Qt.alpha(Theme.surface, 0.94)
            border.color: Theme.accent
            Accessible.role: Accessible.Button
            Accessible.name: modeText.text
            Text {
                id: modeText
                anchors.centerIn: parent
                text: plan.pickMode === "remove" ? qsTr("Removing") : qsTr("Adding")
                color: Theme.text
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
            }
            MouseArea {
                id: modeMouse
                anchors.fill: parent
                acceptedButtons: Qt.AllButtons
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                ToolTip.text: qsTr("Click to turn it off")
                ToolTip.visible: containsMouse
                ToolTip.delay: 500
                onClicked: (ev) => { if (ev.button === Qt.LeftButton) plan.pickModeOffRequested() }
            }
        }
    }

    // while fixtures are locked: what the plan shows (lockText), and an ×
    // that unlocks them. Under the legend when the stage is beside it, beside
    // the legend when the stage is below it: the stage stays where it was
    Rectangle {
        id: lockChip
        visible: plan.lockText.length > 0
        z: 30
        x: legend.visible && !plan.chipUnderLegend ? plan.legendEnd : 8
        y: plan.chipUnderLegend ? plan.legendBottom - 2 : 8
        // as wide as its text, up to the room under the legend (left of the
        // stage beside it, which doesn't move) or the plan beside it
        readonly property real natural: 8 + chipGlyph.implicitWidth + Math.ceil(chipMetrics.advanceWidth(plan.lockText))
                                        + unlockButton.implicitWidth + 2 * chipRow.spacing + 5
        width: plan.chipUnderLegend ? Math.min(natural, plan.chipRoomUnderLegend)
                                    : Math.max(Math.min(120, plan.width - x - 8), Math.min(natural, plan.width - x - 8))
        height: 30
        radius: Theme.radiusSmall
        color: Qt.alpha(Theme.surface, 0.94)
        border.color: Theme.accent
        border.width: 1

        FontMetrics { id: chipMetrics; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }

        // (nothing under it is clicked, nor zoomed)
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: (ev) => ev.accepted = true
        }
        HoverHandler { id: chipHover }
        // (shortened, its whole text first)
        ToolTip {
            visible: chipHover.hovered
            delay: 500
            text: (chipText.truncated || chipText.text !== plan.lockText ? plan.lockText + "\n" : "")
                  + qsTr("The other fixtures are locked on the plan: faded, they can't be selected or moved. Press × to unlock them all")
        }

        Row {
            id: chipRow
            anchors { left: parent.left; leftMargin: 8; right: parent.right; rightMargin: 3; verticalCenter: parent.verticalCenter }
            spacing: 6
            IconLabel {
                id: chipGlyph
                anchors.verticalCenter: parent.verticalCenter
                icon: Theme.iconEye
                size: 12
                color: Theme.accent
            }
            // (too long: the name and the count alone, the name shortened in
            // the middle, the count whole; without them, the middle of it all)
            Text {
                id: chipText
                readonly property real room: chipRow.width - chipGlyph.width - unlockButton.width - 2 * chipRow.spacing
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, room)
                text: {
                    if (plan.lockCount.length === 0 || chipMetrics.advanceWidth(plan.lockText) <= room)
                        return plan.lockText
                    const count = " · " + plan.lockCount
                    return chipMetrics.elidedText(plan.lockName, Qt.ElideMiddle,
                                                  Math.max(0, room - chipMetrics.advanceWidth(count) - 2)) + count
                }
                color: Theme.text
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
                elide: Text.ElideMiddle
            }
            AppButton {
                id: unlockButton
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: 24
                implicitHeight: 24
                leftPadding: 0
                rightPadding: 0
                flat: true
                iconGlyph: Theme.iconClose
                iconSize: 11
                Accessible.name: qsTr("Unlock all the fixtures")
                onClicked: plan.unlockRequested()
            }
        }
    }

    // the legend: each fixture type of the show, its glyph in its colour and
    // how many; a click selects them (Ctrl/Shift+click adds them; with
    // fixtures locked, those that aren't). Folded, its title alone
    // (remembered; with one type it starts folded)
    Rectangle {
        id: legend
        readonly property bool open: Core.settings.planLegend === "open"
                                     || (Core.settings.planLegend === "" && plan.types.length > 1)
        visible: plan.showLegend && plan.types.length > 0
        z: 30
        anchors { left: parent.left; top: parent.top; margins: 8 }
        // as wide as its longest line (up to 300 px: longer names are cut)
        readonly property real linesWidth: {
            let widest = 0
            for (const t of plan.types) {
                const generic = t.model.length === 0
                widest = Math.max(widest, nameMetrics.advanceWidth(generic ? Theme.kindName(t.kind) : t.model)
                                          + makerMetrics.advanceWidth(generic ? qsTr("Generic dimmer") : t.manufacturer))
            }
            // (the glyph, the gaps and the count)
            return widest + 84
        }
        width: Math.min(plan.width - 16, Math.max(legendTitle.implicitWidth + 16, open ? Math.min(300, linesWidth) : 0))
        height: legendColumn.height + 8
        radius: Theme.radiusSmall
        color: Qt.alpha(Theme.surface, 0.94)
        border.color: Theme.border

        FontMetrics { id: nameMetrics; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
        FontMetrics { id: makerMetrics; font.pixelSize: 10 }

        // (nothing under it is clicked, nor zoomed)
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: (ev) => ev.accepted = true
        }

        Column {
            id: legendColumn
            x: 4
            y: 4
            width: parent.width - 8

            Rectangle {
                width: parent.width
                height: 26
                radius: Theme.radiusSmall
                color: titleMouse.containsMouse ? Theme.surfaceHover : "transparent"
                Row {
                    id: legendTitle
                    anchors { left: parent.left; leftMargin: 4; verticalCenter: parent.verticalCenter }
                    spacing: 6
                    IconLabel {
                        anchors.verticalCenter: parent.verticalCenter
                        icon: legend.open ? Theme.iconChevronDown : Theme.iconChevronRight
                        size: 10
                        color: Theme.textDim
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Fixture types (%1)").arg(plan.types.length)
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.Bold
                    }
                    // folded: the glyphs alone
                    Repeater {
                        model: legend.open ? [] : plan.types.slice(0, 8)
                        IconLabel {
                            required property var modelData
                            anchors.verticalCenter: parent.verticalCenter
                            icon: Theme.kindIcon(modelData.kind)
                            size: 12
                            color: Theme.fixtureTypeColor(modelData.colorIndex)
                        }
                    }
                }
                MouseArea {
                    id: titleMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: Core.settings.planLegend = legend.open ? "closed" : "open"
                }
            }

            ListView {
                id: legendList
                visible: legend.open
                width: parent.width
                // (and room under it for the chip of the locked fixtures)
                height: visible ? Math.min(contentHeight, Math.max(60, plan.height - 80 - (plan.lockText.length > 0 ? 38 : 0))) : 0
                clip: true
                interactive: contentHeight > height
                boundsBehavior: Flickable.StopAtBounds
                model: plan.types
                ScrollBar.vertical: AppScrollBar {}

                delegate: Rectangle {
                    id: typeRow
                    required property var modelData
                    readonly property bool generic: modelData.model.length === 0
                    // with fixtures locked: those of its fixtures that aren't
                    // (none: dimmed, a click does nothing)
                    readonly property var pickIds: plan.pickable(modelData.ids)
                    readonly property bool usable: pickIds.length > 0
                    readonly property bool allSelected: usable && pickIds.every(id => plan.selection.indexOf(id) >= 0)
                    readonly property color tint: Theme.fixtureTypeColor(modelData.colorIndex)
                    width: ListView.view.width - (legendList.interactive ? 8 : 0)
                    height: 26
                    radius: Theme.radiusSmall
                    opacity: usable ? 1 : 0.4
                    color: allSelected ? Qt.alpha(Theme.accent, 0.2)
                                       : (rowMouse.containsMouse && usable ? Theme.surfaceHover : "transparent")

                    Item {
                        id: glyphBox
                        anchors { left: parent.left; leftMargin: 2; verticalCenter: parent.verticalCenter }
                        width: 22
                        height: 22
                        Rectangle {
                            anchors.centerIn: parent
                            width: 20
                            height: 20
                            radius: 10
                            color: Theme.surfaceRaised
                            border.color: typeRow.tint
                            border.width: 2
                        }
                        IconLabel {
                            anchors.centerIn: parent
                            icon: Theme.kindIcon(typeRow.modelData.kind)
                            size: 11
                            color: typeRow.tint
                        }
                    }
                    // the model (a generic dimmer: what it stands in for), and the maker
                    Text {
                        id: modelText
                        anchors { left: glyphBox.right; leftMargin: 6; verticalCenter: parent.verticalCenter }
                        width: Math.min(implicitWidth, countText.x - x - 6)
                        text: typeRow.generic ? Theme.kindName(typeRow.modelData.kind) : typeRow.modelData.model
                        // (Parte 2 · 1: without their definition, in orange)
                        color: typeRow.modelData.standIn ? Theme.readable(Theme.warning) : Theme.text
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                    Text {
                        anchors { left: modelText.right; leftMargin: 5; right: countText.left; rightMargin: 6
                                  verticalCenter: parent.verticalCenter }
                        text: typeRow.generic ? qsTr("Generic dimmer") : typeRow.modelData.manufacturer
                        color: Theme.textFaint
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }
                    Text {
                        id: countText
                        anchors { right: parent.right; rightMargin: 6; verticalCenter: parent.verticalCenter }
                        text: typeRow.modelData.count
                        color: Theme.textDim
                        font.family: Theme.monoFamily
                        font.pixelSize: Theme.fontSmall
                    }
                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: typeRow.usable ? Qt.PointingHandCursor : Qt.ArrowCursor
                        ToolTip.visible: containsMouse
                        ToolTip.delay: 600
                        ToolTip.text: (typeRow.generic ? qsTr("Generic dimmer")
                                                       : typeRow.modelData.manufacturer + " " + typeRow.modelData.model)
                                      + " · " + Theme.kindName(typeRow.modelData.kind)
                                      + (typeRow.modelData.standIn ? " · " + qsTr("without its definition") : "")
                                      + "\n" + (!plan.anyLocked ? qsTr("Click: select them. Ctrl+click: add them to the selection. Alt+click: take them out")
                                                : typeRow.usable ? qsTr("Click: select those that aren't locked. Ctrl+click: add them to the selection. Alt+click: take them out")
                                                : qsTr("All of them are locked on the plan"))
                        // Ctrl/Shift or «Sumar»: added (all of them, never
                        // toggled); Alt or «Quitar»: taken out
                        onClicked: (ev) => {
                            const ids = typeRow.pickIds
                            if (ids.length === 0)
                                return
                            plan.pickRequested(ids, Pick.modeOf(ev.modifiers, plan.pickMode, false))
                        }
                    }
                }
            }
        }
    }
}
