/*
  DMX Total Control
  TimelineBlock.qml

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

/**
 * A block of a super scene: drag it (to another track too), drag its edges
 * to resize it, drag the handles of its top corners for the fades. A scene
 * that loops shows where each cycle ends; audio shows its waveform.
 * Ctrl+click adds it to the selection or takes it out, Shift+click selects
 * from the last block clicked; dragging a selected block moves them all.
 */
Item {
    id: blockItem

    property var editor
    property var block: ({})
    objectName: "block" + block.id
    property int trackId: -1
    property bool trackLocked: false

    readonly property bool selected: editor.selectedBlocks.indexOf(block.id) >= 0
    // the only one selected: its fades can be dragged
    readonly property bool single: selected && editor.selectedBlocks.length === 1
    readonly property bool locked: !!block.locked || trackLocked
    // moved with another block of the selection that is dragged
    readonly property bool following: editor.dragBlock >= 0 && editor.dragBlock !== block.id && selected && !locked
    readonly property bool audio: block.type === "Audio"
    readonly property real px: editor.pxPerMs

    // a drag in progress: "move", "left", "right", "fadeIn", "fadeOut"
    property string mode: ""
    // where it was pressed: a time, and a height of the tracks
    property real pressMs: 0
    property real pressY: 0
    property real deltaMs: 0
    // (a hand that trembles in a click drags nothing)
    property bool moved: false
    readonly property bool dragging: mode !== "" && moved
    // for the editor: it goes to other tracks too
    readonly property bool upDown: mode === "move"
    // pressed when it was one of several selected: a click selects it alone
    property bool inGroup: false

    // where it is drawn, the drag included (the group moves as the editor says)
    readonly property real startMs: mode === "move" || following ? block.start + editor.dragDeltaMs
                                  : mode === "left" ? Math.max(0, editor.snap(block.start + deltaMs)) : block.start
    readonly property real endMs: mode === "right" ? Math.max(block.start + 100, editor.snap(block.start + block.duration + deltaMs))
                                 : mode === "left" ? block.start + block.duration
                                 : startMs + block.duration
    readonly property real fadeInMs: mode === "fadeIn" ? Math.max(0, Math.min(block.duration, block.fadeIn + deltaMs)) : block.fadeIn
    readonly property real fadeOutMs: mode === "fadeOut" ? Math.max(0, Math.min(block.duration, block.fadeOut - deltaMs)) : block.fadeOut
    readonly property bool moving: dragging || following && editor.groupMoving

    x: startMs * px - editor.scrollX
    y: 4 + (mode === "move" || following ? editor.dragY : 0)
    z: moving ? 10 : (selected ? 2 : 1)
    width: Math.max(4, (endMs - startMs) * px)
    height: parent ? parent.height - 8 : 50

    readonly property color tint: block.color && block.color.length ? Theme.category(block.color) : Theme.functionColor(block.type)

    Rectangle {
        anchors.fill: parent
        radius: 4
        color: Qt.rgba(blockItem.tint.r, blockItem.tint.g, blockItem.tint.b, blockItem.selected ? 0.6 : 0.38)
        border.color: blockItem.selected ? Qt.lighter(blockItem.tint, 1.5) : blockItem.tint
        border.width: blockItem.selected ? 2 : 1
        opacity: blockItem.moving ? 0.8 : 1
        clip: true

        // the waveform of the audio
        Canvas {
            id: wave
            // the colours of the theme
            readonly property string themeName: Theme.name
            onThemeNameChanged: requestPaint()
            anchors { fill: parent; topMargin: 16; bottomMargin: 2 }
            visible: blockItem.audio
            property int revision: 0
            readonly property var peaks: { revision; return blockItem.audio ? Core.timeline.waveform(blockItem.block.functionId) : [] }
            onPeaksChanged: requestPaint()
            onWidthChanged: requestPaint()
            Connections {
                target: Core.timeline
                function onWaveformReady(id) { if (id === blockItem.block.functionId) wave.revision++ }
            }
            onPaint: {
                let ctx = getContext("2d")
                ctx.reset()
                let p = peaks
                if (!p || p.length === 0)
                    return
                let msPer = Core.timeline.waveformStep()
                let mid = height / 2
                ctx.strokeStyle = Qt.lighter(blockItem.tint, 1.4)
                ctx.lineWidth = 1
                ctx.beginPath()
                for (let x = 0; x < width; x++) {
                    let i = Math.floor(x / blockItem.px / msPer)
                    if (i >= p.length)
                        break
                    let h = p[i] * mid
                    ctx.moveTo(x + 0.5, mid - h)
                    ctx.lineTo(x + 0.5, mid + h)
                }
                ctx.stroke()
            }
        }

        // a scene that loops: where each cycle ends
        Repeater {
            model: !blockItem.audio && !blockItem.block.stretch && blockItem.block.cycle > 0
                   && blockItem.block.cycle * blockItem.px > 8
                   ? Math.min(200, Math.floor((blockItem.endMs - blockItem.startMs - 1) / blockItem.block.cycle)) : 0
            Rectangle {
                required property int index
                x: (index + 1) * blockItem.block.cycle * blockItem.px
                width: 1
                height: parent.height
                color: Qt.alpha(blockItem.tint, 0.6)
            }
        }

        // the fades
        Canvas {
            id: fades
            // the colours of the theme
            readonly property string themeName: Theme.name
            onThemeNameChanged: requestPaint()
            anchors.fill: parent
            property real fin: blockItem.fadeInMs * blockItem.px
            property real fout: blockItem.fadeOutMs * blockItem.px
            onFinChanged: requestPaint()
            onFoutChanged: requestPaint()
            onWidthChanged: requestPaint()
            onPaint: {
                let ctx = getContext("2d")
                ctx.reset()
                ctx.fillStyle = Theme.shadow
                ctx.strokeStyle = Qt.lighter(blockItem.tint, 1.3)
                ctx.lineWidth = 1.5
                if (fin > 0) {
                    ctx.beginPath(); ctx.moveTo(0, 0); ctx.lineTo(fin, 0); ctx.lineTo(0, height); ctx.closePath(); ctx.fill()
                    ctx.beginPath(); ctx.moveTo(0, height); ctx.lineTo(fin, 0); ctx.stroke()
                }
                if (fout > 0) {
                    ctx.beginPath(); ctx.moveTo(width, 0); ctx.lineTo(width - fout, 0); ctx.lineTo(width, height); ctx.closePath(); ctx.fill()
                    ctx.beginPath(); ctx.moveTo(width - fout, 0); ctx.lineTo(width, height); ctx.stroke()
                }
            }
        }

        Row {
            anchors { left: parent.left; top: parent.top; leftMargin: 6 + Math.min(fades.fin, 40); topMargin: 2 }
            spacing: 4
            IconLabel { visible: blockItem.locked; icon: Theme.iconLock; size: 9; color: Theme.textDim }
            Text {
                visible: !!blockItem.block.stretch
                text: "↔"
                color: Theme.text
                font.pixelSize: 11
            }
            CutText {
                over: blockMouse.containsMouse && !blockMouse.pressed
                text: blockItem.block.name || ""
                color: Theme.text
                font.pixelSize: 11
                font.weight: Font.DemiBold
                width: Math.max(0, blockItem.width - 30)
            }
        }
    }

    // the handles of the fades
    Rectangle {
        visible: blockItem.single && !blockItem.locked
        x: Math.min(blockItem.width - 10, fades.fin) - 5
        y: -5
        width: 10; height: 10; radius: 5
        color: Theme.knob
        border.color: blockItem.tint
    }
    Rectangle {
        visible: blockItem.single && !blockItem.locked
        x: Math.max(0, blockItem.width - fades.fout) - 5
        y: -5
        width: 10; height: 10; radius: 5
        color: Theme.knob
        border.color: blockItem.tint
    }

    // the mouse at $p of the timeline, over $trackId
    function dragTo(p) {
        const ms = editor.timeAt(p.x) - pressMs, y = p.y + editor.scrollY - pressY
        moved = moved || Math.abs(ms * px) > 4 || mode === "move" && Math.abs(y) > 4
        if (!moved)
            return
        deltaMs = ms
        if (mode !== "move")
            return
        // this block snaps to the grid, the others keep their distance; the
        // first one stops at 0
        editor.dragY = y
        editor.dragDeltaMs = Math.max(-editor.groupMinStart, editor.snap(block.start + ms) - block.start)
        editor.dragGroupTo(trackId, p.y)
    }
    function endDrag() {
        mode = ""
        editor.dragging = false
        editor.dragged = null
    }

    MouseArea {
        id: blockMouse
        anchors { fill: parent; topMargin: -6 }
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        preventStealing: true

        function zoneAt(mx, my) {
            if (blockItem.locked)
                return "move"
            let y = my - 6
            if (blockItem.single && y < 8 && Math.abs(mx - fades.fin) < 8)
                return "fadeIn"
            if (blockItem.single && y < 8 && Math.abs(mx - (blockItem.width - fades.fout)) < 8)
                return "fadeOut"
            if (mx < 6 && blockItem.width > 16)
                return "left"
            if (mx > blockItem.width - 6 && blockItem.width > 16)
                return "right"
            return "move"
        }
        cursorShape: {
            let z = zoneAt(mouseX, mouseY)
            return z === "left" || z === "right" ? Qt.SizeHorCursor
                 : z === "fadeIn" || z === "fadeOut" ? Qt.PointingHandCursor
                 : blockItem.locked ? Qt.ArrowCursor : Qt.SizeAllCursor
        }

        onPressed: (ev) => {
            let owner = editor
            let id = blockItem.block.id
            let trackId = blockItem.trackId
            blockItem.inGroup = false
            // first a value typed in a field goes to its own block (the field
            // loses the focus), and Delete comes to the editor. That value
            // draws the blocks again, this one too: it is selected, not
            // dragged
            let revision = Core.timeline.revision
            owner.forceActiveFocus()
            let redrawn = Core.timeline.revision !== revision
            if (ev.button === Qt.RightButton) {
                // (the menu acts on the selection when the block is in it)
                if (!owner.isSelected(id))
                    owner.selectOnly(id, trackId)
                if (!redrawn)
                    blockMenu.popupAt(blockMouse, ev.x, ev.y)
                return
            }
            // Ctrl and Shift select, they don't drag
            if (ev.modifiers & Qt.ControlModifier) {
                owner.toggleBlock(id, trackId)
                return
            }
            if (ev.modifiers & Qt.ShiftModifier) {
                owner.selectRange(id, trackId)
                return
            }
            let inGroup = owner.isSelected(id) && owner.selectedBlocks.length > 1
            if (owner.isSelected(id)) {
                owner.anchorBlock = id
                owner.selectedTrack = trackId
            } else {
                owner.selectOnly(id, trackId)
            }
            if (redrawn)
                return
            blockItem.inGroup = inGroup
            blockItem.mode = blockItem.locked ? "" : zoneAt(ev.x, ev.y)
            editor.dragging = blockItem.mode !== ""
            if (blockItem.mode === "move")
                editor.startGroupDrag(id)
            const p = editor.pointer(blockMouse, ev)
            blockItem.pressMs = editor.timeAt(p.x)
            blockItem.pressY = p.y + editor.scrollY
            blockItem.deltaMs = 0
            blockItem.moved = false
            if (blockItem.mode !== "")
                editor.drag(blockItem, p)
        }
        onPositionChanged: (ev) => { if (blockItem.mode !== "") editor.drag(blockItem, editor.pointer(blockMouse, ev)) }
        onReleased: (ev) => {
            let mode = blockItem.mode
            // (released on another track without a move before it too)
            if (mode !== "")
                blockItem.dragTo(editor.pointer(blockMouse, ev))
            let wasDragging = blockItem.dragging
            const fadeIn = Math.round(blockItem.fadeInMs), fadeOut = Math.round(blockItem.fadeOutMs)
            blockItem.endDrag()
            let id = blockItem.block.id
            let showId = editor.showId
            if (mode === "move") {
                let ids = editor.dragIds, delta = Math.round(editor.dragDeltaMs), rows = editor.dragRows
                editor.endGroupDrag()
                if (wasDragging)
                    Core.timeline.moveBlocks(showId, ids, delta, rows)
                else if (blockItem.inGroup)
                    editor.selectOnly(id, blockItem.trackId)
                return
            }
            // a click on a block of several: it alone
            if (!wasDragging && blockItem.inGroup)
                editor.selectOnly(id, blockItem.trackId)
            if (mode === "" || !wasDragging)
                return
            if (mode === "left") {
                let end = blockItem.block.start + blockItem.block.duration
                let start = Math.min(end - 100, Math.max(0, editor.snap(blockItem.block.start + blockItem.deltaMs)))
                Core.timeline.resizeBlock(showId, id, start, end - start)
            } else if (mode === "right") {
                let end = Math.max(blockItem.block.start + 100, editor.snap(blockItem.block.start + blockItem.block.duration + blockItem.deltaMs))
                Core.timeline.resizeBlock(showId, id, blockItem.block.start, end - blockItem.block.start)
            } else if (mode === "fadeIn") {
                Core.timeline.setBlock(showId, id, "fadeIn", fadeIn)
            } else if (mode === "fadeOut") {
                Core.timeline.setBlock(showId, id, "fadeOut", fadeOut)
            }
        }
        onCanceled: { blockItem.endDrag(); editor.endGroupDrag() }
        onDoubleClicked: if (!blockItem.audio) editor.openFunction(blockItem.block.functionId)
    }
    // (rebuilt in the middle of a drag: the drag is over)
    Component.onDestruction: if (mode !== "" && editor) { endDrag(); editor.endGroupDrag() }

    // on the selection, when the block is in it: the block (or how many and
    // which) at the top. Stretched and locked are switches, as this block is
    // (halfway when the others of the selection are not)
    ActionMenu {
        id: blockMenu
        // (taken when it opens: a binding on every block would follow every
        // change of the selection)
        property var ids: []
        onAboutToShow: ids = editor.targets(blockItem.block.id)
        /** The blocks it acts on, worked out only while it is open */
        readonly property var blocks: visible ? ids.map(id => editor.blockInfo(id)).filter(i => i !== null).map(i => i.block) : []
        readonly property bool several: ids.length > 1
        /** Of those that can stretch, how many are stretched; of all, how many are locked */
        readonly property var stretchIds: visible ? editor.stretchable(ids) : []
        readonly property int stretched: blocks.filter(b => b.stretch && stretchIds.indexOf(b.id) >= 0).length
        readonly property int lockedCount: blocks.filter(b => b.locked).length

        // the glyph of the type of its scene, in the colour of the block
        MenuHeader {
            glyph: blockMenu.several ? Theme.iconSelect : Theme.typeIcon(blockItem.block.type || "")
            glyphColor: blockMenu.several ? Theme.textDim : blockItem.tint
            ringColor: blockMenu.several ? Theme.border : blockItem.tint
            title: blockMenu.several ? editor.blocksText(blockMenu.ids.length) : (blockItem.block.name || "")
            subtitle: {
                const b = blockMenu.blocks
                if (!blockMenu.several)
                    return Theme.typeLabel(blockItem.block.type || "")
                return b.slice(0, 3).map(x => x.name).join(", ") + (b.length > 3 ? " +" + (b.length - 3) : "")
            }
        }
        // (the one of this block, in its editor: the glyph of the Scenes page)
        ActionMenuItem {
            text: qsTr("Open the scene")
            glyph: Theme.iconWand
            enabled: shown && !blockItem.audio
            onTriggered: editor.openFunction(blockItem.block.functionId)
        }
        MenuSection {}
        // (Copy is a word, as in the bar below: the icon of copies is Duplicate)
        ActionMenuItem {
            text: qsTr("Copy")
            onTriggered: editor.copy(blockMenu.ids)
        }
        ActionMenuItem {
            text: qsTr("Cut")
            glyph: Theme.iconCut
            // (the blocks are drawn again: the editor is taken first)
            onTriggered: {
                let owner = editor
                owner.cut(blockMenu.ids)
            }
        }
        ActionMenuItem {
            text: qsTr("Duplicate")
            glyph: Theme.iconCopy
            onTriggered: editor.duplicate(blockMenu.ids)
        }
        MenuSection {}
        // on: one cycle lasts the whole block; off: the scene loops in it
        // (the ↔ of a stretched block)
        ActionMenuItem {
            text: qsTr("Stretch the scene to fit the block")
            glyph: Theme.iconArrowsH
            enabled: shown && !blockItem.audio && blockItem.block.cycle > 0
            toggle: true
            toggleOn: !!blockItem.block.stretch
            toggleMixed: blockMenu.stretched > 0 && blockMenu.stretched < blockMenu.stretchIds.length
            hint: toggleMixed ? blockMenu.stretched + "/" + blockMenu.stretchIds.length : ""
            onTriggered: Core.timeline.setBlocks(editor.showId, editor.stretchable(blockMenu.ids), "stretch", !blockItem.block.stretch)
        }
        ActionMenuItem {
            text: qsTr("Lock")
            glyph: Theme.iconLock
            toggle: true
            toggleOn: !!blockItem.block.locked
            toggleMixed: blockMenu.lockedCount > 0 && blockMenu.lockedCount < blockMenu.blocks.length
            hint: toggleMixed ? blockMenu.lockedCount + "/" + blockMenu.blocks.length : ""
            onTriggered: Core.timeline.setBlocks(editor.showId, blockMenu.ids, "locked", !blockItem.block.locked)
        }
        MenuSection {}
        ActionMenuItem {
            text: qsTr("Delete")
            glyph: Theme.iconTrash
            danger: true
            enabled: shown && editor.deletable(blockMenu.ids).length > 0
            // (the blocks are drawn again: the editor is taken first)
            onTriggered: {
                let owner = editor
                Core.timeline.removeBlocks(owner.showId, blockMenu.ids)
                owner.selectOnly(-1)
            }
        }
    }
}
