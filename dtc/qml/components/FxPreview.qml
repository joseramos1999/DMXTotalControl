/*
  DMX Total Control
  FxPreview.qml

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
import DMXTotalControl.Backend
import "fxshapes.js" as Shapes

/**
 * An FX in motion, fixture by fixture: a bar each (the wave around the base)
 * or, for pan/tilt, a dot each on the figure. With a pattern over the 2D plan,
 * the fixtures where they hang, and its centre, which the mouse moves.
 * $sample(cyclePos) gives the fixtures at a point of the effect.
 */
Canvas {
    id: preview
    // the colours of the theme
    readonly property string themeName: Theme.name
    onThemeNameChanged: requestPaint()

    property var fx: ({})
    /** The BPM an FX at the BPM of the show goes at (the rhythm tapped on
     *  the button of its scene, when it has one) */
    property real showBpm: Core.exactBpm
    /** function(cyclePos) -> [{ value } or { x, y }]; while the FX plays the
     *  backends give where it is as it goes out, whatever cyclePos */
    property var sample: null
    property bool running: visible

    property real cyclePos: 0
    property var items: []

    /** The centre of the pattern moved: across and down the fixtures, 0-100 */
    signal centreMoved(int x, int y)
    readonly property int plan: fx.plan || 0
    /** The rectangle its fixtures take on the plan, in here { x, y, width,
     *  height, left, top (mm), scale }; null: no pattern, or nothing to draw it by */
    readonly property var area: {
        const hung = plan > 0 ? items.filter(p => p.hung !== undefined).map(p => p.hung) : []
        if (hung.length === 0)
            return null
        const left = Math.min(...hung.map(r => r.left)), top = Math.min(...hung.map(r => r.top))
        const across = Math.max(...hung.map(r => r.right)) - left, down = Math.max(...hung.map(r => r.bottom)) - top
        // (all in one place: the engine goes by their order, the bars show it)
        if (across < 50 && down < 50)
            return null
        const margin = 16
        const scale = Math.min((width - 2 * margin) / Math.max(1, across), (height - 2 * margin) / Math.max(1, down))
        return { x: (width - across * scale) / 2, y: (height - down * scale) / 2, width: across * scale, height: down * scale,
                 left: left, top: top, scale: scale }
    }
    /** Whether its centre counts: side to side has none, and around and spiral
     *  go along the ones that hang in one row (FXScene::planSpots) */
    readonly property bool centred: area !== null &&
        (plan === 2 || (plan > 2 && area.width <= 20 * area.height && area.height <= 20 * area.width))

    readonly property var colours: ["#ae3ec9", "#3d8bfd", "#30a46c", "#f5a524", "#e5484d", "#17a2b8", "#d6336c", Theme.text]

    Timer {
        interval: 40
        repeat: true
        running: preview.running && preview.sample !== null
        onTriggered: {
            let bpm = preview.fx.syncBpm ? preview.showBpm : (preview.fx.bpm || 0)
            preview.cyclePos += 0.04 / 60 * bpm * (preview.fx.multiplier || 1)
            preview.items = preview.sample(preview.cyclePos) || []
            preview.requestPaint()
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: preview.centred
        cursorShape: enabled ? Qt.CrossCursor : Qt.ArrowCursor
        preventStealing: true
        property bool moving: false
        function move(mouse) {
            const a = preview.area
            if (!moving || a === null)
                return
            // (a side they don't take: nothing across it)
            const part = (v, size, now) => size < 1 ? now : Math.round(Math.max(0, Math.min(1, v / size)) * 100)
            const x = part(mouse.x - a.x, a.width, preview.fx.planX), y = part(mouse.y - a.y, a.height, preview.fx.planY)
            if (x !== preview.fx.planX || y !== preview.fx.planY)
                preview.centreMoved(x, y)
        }
        onPressed: (mouse) => { moving = true; move(mouse) }
        onPositionChanged: (mouse) => move(mouse)
        onReleased: moving = false
        onDoubleClicked: { moving = false; preview.centreMoved(50, 50) }
    }

    onPaint: {
        let ctx = getContext("2d")
        ctx.reset()
        ctx.fillStyle = Theme.background
        ctx.fillRect(0, 0, width, height)
        let n = items.length
        if (n === 0)
            return

        const a = preview.area
        if (a !== null) {
            const side = (Shapes.axesOf(preview.fx.mode || 1) || {}).side
            for (const p of items) {
                if (p.atX === undefined)
                    continue
                const v = p.value || 0
                const x = a.x + (p.atX - a.left) * a.scale + (p.x || 0) * 10
                const y = a.y + (p.atY - a.top) * a.scale - (p.y || 0) * 10
                ctx.beginPath()
                ctx.arc(x, y, 5, 0, Math.PI * 2)
                ctx.fillStyle = Theme.accent
                // (as bright as the shape is high: its side of the base)
                ctx.globalAlpha = preview.fx.panTilt ? 1 : Math.max(0, Math.min(1, side === "above" ? v : side === "below" ? 1 + v : (1 + v) / 2))
                ctx.fill()
                ctx.globalAlpha = 1
                ctx.strokeStyle = Theme.borderStrong
                ctx.lineWidth = 1
                ctx.stroke()
            }
            if (preview.centred) {
                const cx = a.x + a.width * preview.fx.planX / 100, cy = a.y + a.height * preview.fx.planY / 100
                ctx.strokeStyle = Theme.text
                ctx.lineWidth = 1.5
                ctx.beginPath()
                ctx.moveTo(cx - 7, cy); ctx.lineTo(cx + 7, cy)
                ctx.moveTo(cx, cy - 7); ctx.lineTo(cx, cy + 7)
                ctx.stroke()
            }
            return
        }

        if (preview.fx.panTilt) {
            // each fixture is a dot around its base position
            let side = Math.min(width, height) - 16
            let cx = width / 2, cy = height / 2
            ctx.strokeStyle = Theme.border
            ctx.lineWidth = 1
            ctx.strokeRect(cx - side / 2, cy - side / 2, side, side)
            ctx.beginPath(); ctx.moveTo(cx - side / 2, cy); ctx.lineTo(cx + side / 2, cy); ctx.stroke()
            ctx.beginPath(); ctx.moveTo(cx, cy - side / 2); ctx.lineTo(cx, cy + side / 2); ctx.stroke()
            for (let i = 0; i < n; i++) {
                let p = items[i]
                ctx.fillStyle = colours[i % colours.length]
                ctx.beginPath()
                ctx.arc(cx + (p.x || 0) * side / 2 * 0.9, cy - (p.y || 0) * side / 2 * 0.9, 5, 0, Math.PI * 2)
                ctx.fill()
            }
            return
        }

        // a bar for each fixture, up or down from the base line
        let gap = 3
        let w = Math.max(3, (width - gap * (n + 1)) / n)
        let mid = height / 2
        ctx.strokeStyle = Theme.borderStrong
        ctx.setLineDash([3, 3])
        ctx.beginPath(); ctx.moveTo(0, mid); ctx.lineTo(width, mid); ctx.stroke()
        ctx.setLineDash([])
        for (let i = 0; i < n; i++) {
            let v = items[i].value || 0
            let x = gap + i * (w + gap)
            let h = v * (height / 2 - 4)
            ctx.fillStyle = colours[i % colours.length]
            if (h >= 0)
                ctx.fillRect(x, mid - h, w, Math.max(1, h))
            else
                ctx.fillRect(x, mid, w, Math.max(1, -h))
        }
    }
}
