/*
  DMX Total Control
  SectionView.qml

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
import QtQuick.Layouts
import DMXTotalControl
import DMXTotalControl.Backend

/**
 * One section of a SHOW page: a table of buttons or faders
 * that fill its cells, a group, or a utility like a clock or a timer.
 */
Rectangle {
    id: view

    property var section: ({})
    /** The ShowPage: edit mode, selection, drag item */
    property var surface: null
    /** Half of a split (SectionNode): a group section can fold to its strip,
     *  across when the halves are one above the other */
    property bool inSplit: false
    property bool foldsUp: false
    /** Folding changes the show: not in a locked SHOW (a kiosk) */
    readonly property bool canFold: surface !== null && !surface.locked
    function setFolded(props) {
        Core.surface.updateSection(surface.currentPage, sid, props)
    }

    readonly property string sid: section.id || ""
    readonly property string type: section.type || "empty"
    readonly property bool editing: surface !== null && surface.editing
    readonly property bool selected: editing && surface.selectedSection === sid
    readonly property var items: section.items || ({})
    /** A row of playbacks that follows the current playback page: its header pages */
    readonly property bool followsPlaybackPage: type === "playbacks" && (section.playbackPage === undefined || section.playbackPage < 0)
    /** The title bar, the same in edit mode: without one, the tools of the
     *  edit mode float over the section (the bar would take the room of its table) */
    readonly property bool hasHeader: (section.title || "").length > 0 || followsPlaybackPage

    /** The smallest cells of the tables, and the gap between them */
    readonly property var minCell: ({ buttons: Qt.size(56, 36), faders: Qt.size(44, 0), dials: Qt.size(64, 76) })
    readonly property int tableGap: 3
    /** The width where its table doesn't have to scroll, with the margins
     *  (only those for what fits anywhere): in edit mode the page widens to
     *  it (SectionNode, ShowPage), up to its width without the panel */
    readonly property real minimumWidth: {
        const cell = minCell[type]
        const cols = Math.max(1, section.cols || 1)
        return (cell === undefined ? 0 : cols * cell.width + (cols - 1) * tableGap) + 8
    }

    /** Its own background (section.background): a tint of the surface, so
     *  the buttons on it stand out and the text keeps reading. 35 %, less
     *  where the faintest text of the theme (the icons of disabled buttons,
     *  drawn straight on it) wouldn't read (2:1); the same in remote.js */
    readonly property bool tinted: !!section.background
    readonly property color backgroundColor: {
        if (!tinted)
            return Theme.surface
        const tint = Theme.category(section.background)
        let t = 0.35
        let c = Theme.mix(Theme.surface, tint, t)
        while (Theme.contrast(Theme.textFaint, c) < 2.0 && t > 0.1) {
            t -= 0.05
            c = Theme.mix(Theme.surface, tint, t)
        }
        return c
    }
    /** The text straight on it: the colours of the theme, or those that read */
    readonly property color textColor: tinted ? Theme.readableOn(Theme.text, backgroundColor) : Theme.text
    readonly property color textDimColor: tinted ? Theme.readableOn(Theme.textDim, backgroundColor) : Theme.textDim
    readonly property color textFaintColor: tinted ? Theme.readableOn(Theme.textFaint, backgroundColor) : Theme.textFaint

    radius: Theme.radius
    color: type === "empty" && !editing && !tinted ? "transparent" : backgroundColor
    border.color: selected ? Theme.accent : (editing ? Theme.borderStrong : Theme.border)
    border.width: selected ? 2 : 1
    clip: true

    // ------------------------------------------------------------ header
    Rectangle {
        id: header
        visible: view.hasHeader
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 1 }
        height: visible ? 26 : 0
        radius: Theme.radius
        color: view.selected ? Qt.alpha(Theme.accent, 0.18) : "transparent"

        Text {
            anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter; right: pager.visible ? pager.left : tools.left; rightMargin: 6 }
            text: (view.section.title || "").length ? view.section.title : view.surface ? view.surface.typeName(view.type) : ""
            color: (view.section.title || "").length ? view.textColor : view.textDimColor
            font.pixelSize: Theme.fontSmall
            font.weight: Font.Bold
            font.capitalization: Font.AllUppercase
            elide: Text.ElideRight
        }
        MouseArea {
            anchors.fill: parent
            enabled: view.editing
            onClicked: view.surface.selectSection(view.sid)
        }
        // playbacks that follow the playback page: ◀ the page ▶
        Row {
            id: pager
            visible: view.followsPlaybackPage
            anchors { right: tools.visible ? tools.left : parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
            spacing: 4
            AppButton {
                implicitHeight: 22
                implicitWidth: 26
                flat: true
                iconGlyph: Theme.iconStepBackward
                enabled: Core.playbacks.currentPage > 0
                onClicked: Core.playbacks.previousPage()
                ToolTip.text: qsTr("Previous playback page")
                ToolTip.visible: hovered
                ToolTip.delay: 500
                MapTarget { target: ({ target: "playbackPagePrevious" }) }
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, Math.max(40, header.width / 3))
                text: Core.playbacks.pageNames[Core.playbacks.currentPage] || ""
                color: view.textColor
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            AppButton {
                implicitHeight: 22
                implicitWidth: 26
                flat: true
                iconGlyph: Theme.iconStepForward
                enabled: Core.playbacks.currentPage < Core.playbacks.pageCount - 1
                onClicked: Core.playbacks.nextPage()
                ToolTip.text: qsTr("Next playback page")
                ToolTip.visible: hovered
                ToolTip.delay: 500
                MapTarget { target: ({ target: "playbackPageNext" }) }
            }
        }
        EditTools {
            id: tools
            visible: view.editing
            anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
        }
    }

    // the tools of the edit mode: split the section in two, remove it
    component Tool: AppButton {
        implicitHeight: 22
        implicitWidth: 26
        flat: true
        ToolTip.visible: hovered
        ToolTip.delay: 400
    }
    component EditTools: Row {
        spacing: 2
        Tool {
            iconGlyph: Theme.iconArrowsH
            ToolTip.text: qsTr("Split in two halves, side by side")
            onClicked: view.surface.split(view.sid, "h")
        }
        Tool {
            iconGlyph: Theme.iconArrowsV
            ToolTip.text: qsTr("Split in two halves, one above the other")
            onClicked: view.surface.split(view.sid, "v")
        }
        Tool {
            iconGlyph: Theme.iconClose
            ToolTip.text: qsTr("Remove this section")
            onClicked: view.surface.removeSection(view.sid)
        }
    }

    // edit mode, no title bar: what it shows and its tools over its top
    // right corner, while the mouse is over it or it is selected (not
    // over the cell selected in it)
    HoverHandler {
        id: hover
        enabled: view.editing
    }
    Rectangle {
        id: editBadge
        visible: view.editing && !view.hasHeader && (hover.hovered || (view.selected && view.surface.selectedCell < 0))
        z: 10
        anchors { top: parent.top; right: parent.right; topMargin: 2; rightMargin: 2 }
        width: Math.min(badgeName.implicitWidth + badgeTools.implicitWidth + 20, parent.width - 4)
        height: 24
        radius: Theme.radiusSmall
        color: view.selected ? Qt.tint(Theme.surfaceRaised, Qt.alpha(Theme.accent, 0.18)) : Theme.surfaceRaised
        border.color: view.selected ? Theme.accent : Theme.borderStrong
        // a click on it selects the section (a table: without a cell)
        MouseArea {
            anchors.fill: parent
            onClicked: view.surface.selectSection(view.sid)
        }
        Text {
            id: badgeName
            anchors { left: parent.left; leftMargin: 8; right: badgeTools.left; rightMargin: 4; verticalCenter: parent.verticalCenter }
            // (a narrow section: the tools only)
            visible: width > 24
            text: view.surface ? view.surface.typeName(view.type) : ""
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            font.weight: Font.Bold
            font.capitalization: Font.AllUppercase
            elide: Text.ElideRight
        }
        EditTools {
            id: badgeTools
            anchors { right: parent.right; rightMargin: 2; verticalCenter: parent.verticalCenter }
        }
    }

    // ------------------------------------------------------------ content
    Loader {
        id: content
        anchors { left: parent.left; right: parent.right; top: header.bottom; bottom: parent.bottom; margins: 4 }
        sourceComponent: {
            switch (view.type) {
            case "buttons": return buttonsContent
            case "faders": return fadersContent
            case "group": return groupContent
            case "groups": return groupsContent
            case "mixer": return mixerContent
            case "clock": return clockContent
            case "timer": return timerContent
            case "bpm": return bpmContent
            case "notes": return notesContent
            case "running": return runningContent
            case "monitor": return monitorContent
            case "dials": return dialsContent
            case "colour": return colourContent
            case "xy": return xyContent
            case "image": return imageContent
            case "playbacks": return playbacksContent
            case "palettes": return palettesContent
            default: return emptyContent
            }
        }
    }

    // in edit mode, sections without cells are selected with a click anywhere
    MouseArea {
        anchors.fill: content
        visible: view.editing && view.type !== "buttons" && view.type !== "faders" && view.type !== "dials" && view.type !== "empty"
        onClicked: view.surface.selectSection(view.sid)
    }

    // ------------------------------------------------------------ tables
    // a cell of a table: the control, or an empty place to fill in edit mode
    component Cell: Item {
        id: cell
        required property int index
        objectName: "cell" + index
        readonly property var item: view.items[String(index)]
        readonly property bool cellSelected: view.selected && view.surface.selectedCell === index

        // drop a scene from the list, or a control from another cell
        DropArea {
            id: drop
            anchors.fill: parent
            enabled: view.editing
            keys: ["dtc-show-scene", "dtc-show-cell"]
            onDropped: (ev) => {
                let d = view.surface.dragItem
                if (d.kind === "scene")
                    view.surface.dropScene(view.sid, cell.index, d.functionId)
                else
                    view.surface.moveCell(d.sectionId, d.cell, view.sid, cell.index)
                ev.accept()
            }
        }
        Rectangle {
            anchors.fill: parent
            visible: view.editing && (cell.item === undefined || drop.containsDrag)
            radius: Theme.radiusSmall
            color: drop.containsDrag ? Qt.alpha(Theme.accent, 0.25) : "transparent"
            border.color: cell.cellSelected ? Theme.accent : Theme.border
            border.width: cell.cellSelected ? 2 : 1
            Text {
                anchors.centerIn: parent
                visible: cell.item === undefined
                text: "+"
                color: view.textFaintColor
                font.pixelSize: Math.min(22, parent.height / 3)
            }
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -2
            visible: cell.cellSelected && cell.item !== undefined
            radius: Theme.radiusSmall + 2
            color: "transparent"
            border.color: Theme.accent
            border.width: 2
            z: 2
        }
        // edit: select, or drag to another cell
        MouseArea {
            id: cellMouse
            anchors.fill: parent
            z: 3
            enabled: view.editing
            drag.target: cell.item !== undefined ? view.surface.dragItem : null
            drag.threshold: 6
            // (smoothed, it is left behind by the first pull and falls beside the pointer)
            drag.smoothed: false
            preventStealing: true
            onPressed: (ev) => {
                view.surface.selectCell(view.sid, cell.index)
                if (cell.item !== undefined)
                    view.surface.beginDrag(cellMouse, ev, "cell", view.sid, cell.index, -1, qsTr("Move"))
            }
            onPositionChanged: if (drag.active) view.surface.dragItem.dragging = true
            onReleased: view.surface.dragItem.drop()
            onCanceled: view.surface.dragItem.dragging = false
        }
    }

    // A table in a section too small for it: its cells keep a size to read
    // and press them, and it scrolls (only then: otherwise it fills the section)
    component TableArea: Flickable {
        id: area
        objectName: "sectionTable"
        /** The smallest cell, and how many there are */
        property real minCellWidth: 0
        property real minCellHeight: 0
        property int cols: 1
        property int rows: 1
        readonly property int gap: view.tableGap
        readonly property real tableWidth: Math.max(width, cols * minCellWidth + (cols - 1) * gap)
        readonly property real tableHeight: Math.max(height, rows * minCellHeight + (rows - 1) * gap)
        clip: true
        contentWidth: tableWidth
        contentHeight: tableHeight
        interactive: contentWidth > width + 1 || contentHeight > height + 1
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: AppScrollBar {}
        ScrollBar.horizontal: AppScrollBar {}
        DragScroll {
            scrolls: area
            dragged: view.surface ? view.surface.dragItem : null
            running: view.editing && view.surface.dragItem.dragging
        }
    }

    Component {
        id: buttonsContent
        TableArea {
            id: buttonsArea
            cols: Math.max(1, view.section.cols || 1)
            rows: Math.max(1, view.section.rows || 1)
            minCellWidth: view.minCell.buttons.width
            minCellHeight: view.minCell.buttons.height
            Grid {
                id: grid
                width: buttonsArea.tableWidth
                height: buttonsArea.tableHeight
                columns: buttonsArea.cols
                spacing: buttonsArea.gap
                Repeater {
                    model: buttonsArea.cols * buttonsArea.rows
                    Cell {
                        width: (grid.width - (buttonsArea.cols - 1) * grid.spacing) / buttonsArea.cols
                        height: (grid.height - (buttonsArea.rows - 1) * grid.spacing) / buttonsArea.rows
                        SurfaceButton {
                            anchors.fill: parent
                            visible: parent.item !== undefined
                            item: parent.item || ({})
                            editing: view.editing
                            sectionId: view.sid
                            cellIndex: parent.index
                        }
                    }
                }
            }
        }
    }

    Component {
        id: fadersContent
        TableArea {
            id: fadersArea
            cols: Math.max(1, view.section.cols || 1)
            minCellWidth: view.minCell.faders.width
            Row {
                id: row
                width: fadersArea.tableWidth
                height: fadersArea.tableHeight
                spacing: fadersArea.gap
                Repeater {
                    model: fadersArea.cols
                    Cell {
                        width: (row.width - (fadersArea.cols - 1) * row.spacing) / fadersArea.cols
                        height: row.height
                        SurfaceFader {
                            anchors.fill: parent
                            visible: parent.item !== undefined
                            item: parent.item || ({})
                            editing: view.editing
                            page: view.surface ? view.surface.currentPage : 0
                            sectionId: view.sid
                            cellIndex: parent.index
                        }
                    }
                }
            }
        }
    }

    Component {
        id: dialsContent
        TableArea {
            id: dialsArea
            cols: Math.max(1, view.section.cols || 1)
            rows: Math.max(1, view.section.rows || 1)
            minCellWidth: view.minCell.dials.width
            minCellHeight: view.minCell.dials.height
            Grid {
                id: dialGrid
                width: dialsArea.tableWidth
                height: dialsArea.tableHeight
                columns: dialsArea.cols
                spacing: dialsArea.gap
                Repeater {
                    model: dialsArea.cols * dialsArea.rows
                    Cell {
                        width: (dialGrid.width - (dialsArea.cols - 1) * dialGrid.spacing) / dialsArea.cols
                        height: (dialGrid.height - (dialsArea.rows - 1) * dialGrid.spacing) / dialsArea.rows
                        SurfaceDial {
                            anchors.fill: parent
                            visible: parent.item !== undefined
                            item: parent.item || ({})
                            editing: view.editing
                        }
                    }
                }
            }
        }
    }

    // ------------------------------------------------------------ playbacks (playback bar)
    // the strips of the Playbacks page: of the current playback page or of a
    // fixed one, from a first playback. Editing, a scene dropped on a strip
    // puts it there
    Component {
        id: playbacksContent
        Row {
            id: pbRow
            readonly property int first: Math.max(0, view.section.first || 0)
            // (a page has 20 playbacks at most)
            readonly property int cols: Math.max(1, Math.min(view.section.cols || 1, 20 - first))
            spacing: 3
            Repeater {
                model: pbRow.cols
                PlaybackStrip {
                    required property int index
                    width: (pbRow.width - (pbRow.cols - 1) * pbRow.spacing) / pbRow.cols
                    height: pbRow.height
                    compact: height < 260
                    page: view.followsPlaybackPage ? -1 : view.section.playbackPage
                    slot: pbRow.first + index
                    editing: view.editing
                    locked: view.surface !== null && (view.surface.locked || view.surface.editLocked)
                    showBack: view.section.showBack !== false
                    showFlash: view.section.showFlash !== false
                    showCue: view.section.showCue !== false
                    dragSource: view.surface ? view.surface.dragItem : null
                    onOpenScene: (id) => view.surface.openScene(id)
                }
            }
        }
    }

    // ------------------------------------------------------------ colour wheel
    Component {
        id: colourContent
        Item {
            id: colourBox
            property int tick: 0
            readonly property int pageIndex: view.surface ? view.surface.currentPage : 0
            readonly property color current: { tick; Core.surface.revision; return Core.surface.colour(pageIndex, view.sid) }
            readonly property var swatches: ["#ffffff", "#ff0000", "#ff7f00", "#ffff00", "#00ff00", "#00ffff", "#0000ff", "#ff00ff"]
            function pick(c) { Core.surface.setColour(pageIndex, view.sid, c) }
            Connections {
                target: Core.programmer
                function onValuesChanged() { colourBox.tick++ }
            }

            Canvas {
                id: wheel
                readonly property real side: Math.min(parent.width, parent.height - 48)
                width: side
                height: side
                anchors.horizontalCenter: parent.horizontalCenter
                onWidthChanged: requestPaint()
                onPaint: {
                    let ctx = getContext("2d")
                    ctx.reset()
                    let r = width / 2 - 2, c = width / 2
                    if (r <= 4)
                        return
                    // hue all around (0° to the right, counter clockwise), white in the middle
                    for (let i = 0; i < 360; i += 2) {
                        ctx.fillStyle = Qt.hsva(i / 360, 1, 1, 1)
                        ctx.beginPath()
                        ctx.moveTo(c, c)
                        ctx.arc(c, c, r, -(i + 2.5) * Math.PI / 180, -i * Math.PI / 180, false)
                        ctx.closePath()
                        ctx.fill()
                    }
                    let g = ctx.createRadialGradient(c, c, 0, c, c, r)
                    g.addColorStop(0, "#ffffffff")
                    g.addColorStop(1, "#00ffffff")
                    ctx.fillStyle = g
                    ctx.beginPath(); ctx.arc(c, c, r, 0, Math.PI * 2); ctx.fill()
                }
                // where the colour is now
                Rectangle {
                    readonly property real r: wheel.width / 2 - 2
                    readonly property real hue: Math.max(0, colourBox.current.hsvHue)
                    readonly property real sat: colourBox.current.hsvSaturation
                    visible: colourBox.current.valid
                    width: 16; height: 16; radius: 8
                    color: colourBox.current
                    border.color: "white"
                    border.width: 2
                    x: wheel.width / 2 + Math.cos(hue * Math.PI * 2) * sat * r - width / 2
                    y: wheel.height / 2 - Math.sin(hue * Math.PI * 2) * sat * r - height / 2
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: !view.editing
                    function apply(x, y) {
                        let c = wheel.width / 2
                        let dx = x - c, dy = c - y
                        let hue = Math.atan2(dy, dx) / (Math.PI * 2)
                        if (hue < 0) hue += 1
                        let sat = Math.min(1, Math.hypot(dx, dy) / (c - 2))
                        colourBox.pick(Qt.hsva(hue, sat, 1, 1))
                    }
                    onPressed: (ev) => apply(ev.x, ev.y)
                    onPositionChanged: (ev) => { if (pressed) apply(ev.x, ev.y) }
                }
            }

            Row {
                anchors { bottom: parent.bottom; bottomMargin: 6; horizontalCenter: parent.horizontalCenter }
                spacing: 4
                Repeater {
                    model: colourBox.swatches
                    Rectangle {
                        required property string modelData
                        width: 28; height: 28; radius: 14
                        color: modelData
                        opacity: Theme.lightLevel
                        border.color: Theme.border
                        MouseArea { anchors.fill: parent; enabled: !view.editing; onClicked: colourBox.pick(parent.modelData) }
                    }
                }
                AppButton {
                    text: qsTr("Release")
                    implicitHeight: 28
                    enabled: !view.editing
                    ToolTip.text: qsTr("Give the colour back to the scenes"); ToolTip.visible: hovered
                    onClicked: Core.surface.releaseSection(colourBox.pageIndex, view.sid)
                }
            }
        }
    }

    // ------------------------------------------------------------ XY grid (pan and tilt)
    Component {
        id: xyContent
        Item {
            id: xyBox
            property int tick: 0
            readonly property int pageIndex: view.surface ? view.surface.currentPage : 0
            readonly property var pos: { tick; Core.surface.revision; return Core.surface.xy(pageIndex, view.sid) }
            Connections {
                target: Core.programmer
                function onValuesChanged() { xyBox.tick++ }
            }

            Rectangle {
                id: pad
                readonly property real side: Math.min(parent.width, parent.height - 48)
                width: side
                height: side
                anchors.horizontalCenter: parent.horizontalCenter
                radius: Theme.radiusSmall
                color: Theme.background
                border.color: Theme.border
                Repeater {
                    model: 3
                    Rectangle { required property int index; x: pad.width * (index + 1) / 4; width: 1; height: pad.height; color: Theme.border }
                }
                Repeater {
                    model: 3
                    Rectangle { required property int index; y: pad.height * (index + 1) / 4; height: 1; width: pad.width; color: Theme.border }
                }
                Rectangle {
                    width: 18; height: 18; radius: 9
                    color: Theme.functionColor("EFX")
                    border.color: Theme.textOn(color)
                    border.width: 2
                    opacity: xyBox.pos.available ? 1 : 0.4
                    x: (xyBox.pos.x !== undefined ? xyBox.pos.x : 0.5) * pad.width - width / 2
                    y: (1 - (xyBox.pos.y !== undefined ? xyBox.pos.y : 0.5)) * pad.height - height / 2
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: !view.editing
                    function apply(x, y) {
                        Core.surface.setXY(xyBox.pageIndex, view.sid, Math.max(0, Math.min(1, x / pad.width)),
                                           Math.max(0, Math.min(1, 1 - y / pad.height)))
                    }
                    onPressed: (ev) => apply(ev.x, ev.y)
                    onPositionChanged: (ev) => { if (pressed) apply(ev.x, ev.y) }
                }
            }
            Row {
                anchors { bottom: parent.bottom; bottomMargin: 6; horizontalCenter: parent.horizontalCenter }
                spacing: 6
                AppButton {
                    text: qsTr("Centre")
                    implicitHeight: 28
                    enabled: !view.editing
                    onClicked: Core.surface.setXY(xyBox.pageIndex, view.sid, 0.5, 0.5)
                }
                AppButton {
                    text: qsTr("Release")
                    implicitHeight: 28
                    enabled: !view.editing
                    ToolTip.text: qsTr("Give the position back to the scenes"); ToolTip.visible: hovered
                    onClicked: Core.surface.releaseSection(xyBox.pageIndex, view.sid)
                }
            }
        }
    }

    // ------------------------------------------------------------ palettes (ola 4)
    // the palettes of «Programar» in big buttons, the fixture groups above:
    // each one on the group chosen or off it, live
    Component {
        id: palettesContent
        PalettesSection {
            section: view.section
            pageIndex: view.surface ? view.surface.currentPage : 0
            sid: view.sid
            editing: view.editing
            backgroundColor: view.backgroundColor
            textColor: view.textColor
            textDimColor: view.textDimColor
            textFaintColor: view.textFaintColor
        }
    }

    // ------------------------------------------------------------ image
    Component {
        id: imageContent
        Item {
            Image {
                anchors.fill: parent
                source: view.section.image ? (view.section.image.indexOf("file:") === 0 ? view.section.image
                                                                                       : "file:///" + view.section.image) : ""
                fillMode: view.section.fit === "fill" ? Image.PreserveAspectCrop : Image.PreserveAspectFit
                asynchronous: true
                clip: true
                smooth: true
            }
            Text {
                anchors.centerIn: parent
                visible: !view.section.image
                text: qsTr("Choose an image in the properties")
                color: view.textFaintColor
            }
        }
    }

    // ------------------------------------------------------------ groups
    Component {
        id: groupContent
        Item {
            readonly property Zone zone: { Core.zones.count; return Core.zones.zoneById(view.section.zoneId) }
            ZoneColumn {
                anchors.fill: parent
                visible: parent.zone !== null
                zoneObject: parent.zone
                operatorMode: true
                border.width: 0
                color: "transparent"
                // in half of a page: folded to a strip, the other half grows
                folded: view.section.folded === true
                canFold: view.inSplit && view.canFold
                foldsUp: view.foldsUp
                onFoldToggled: view.setFolded({ folded: !folded })
            }
            Text {
                anchors.centerIn: parent
                width: parent.width - 20
                visible: parent.zone === null
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: qsTr("Choose a group in the properties")
                color: view.textFaintColor
            }
        }
    }

    Component {
        id: mixerContent
        MixerRow {
            fit: true
            interactive: !view.editing
        }
    }

    Component {
        id: groupsContent
        Flickable {
            id: groupsView
            objectName: "sectionGroups"
            contentWidth: groupsRow.width
            contentHeight: height
            clip: true
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            interactive: contentWidth > width
            ScrollBar.horizontal: AppScrollBar {}
            SideWheel { scrolls: groupsView }

            Row {
                id: groupsRow
                height: groupsView.height - (groupsView.interactive ? 12 : 0)
                spacing: 6
                // the groups folded here, by ID ("3,7"): strips, the others share the rest
                readonly property var foldedIds: String(view.section.foldedGroups ?? "").split(",")
                                                     .filter(s => s.length > 0).map(Number)
                readonly property int foldedCount: { Core.zones.count; return foldedIds.filter(id => Core.zones.zoneById(id) !== null).length }
                Repeater {
                    model: Core.zones
                    delegate: ZoneColumn {
                        required property var zone
                        required property int index
                        zoneObject: zone
                        zoneIndex: index
                        operatorMode: true
                        folded: groupsRow.foldedIds.indexOf(zone.id) >= 0
                        canFold: view.canFold
                        // (narrower, its scenes don't read: the groups go by)
                        width: folded ? foldedSize
                                      : Math.max(180, (groupsView.width - (Core.zones.count - 1) * groupsRow.spacing - groupsRow.foldedCount * foldedSize)
                                                      / Math.max(1, Core.zones.count - groupsRow.foldedCount))
                        height: groupsRow.height
                        onFoldToggled: {
                            const ids = folded ? groupsRow.foldedIds.filter(id => id !== zone.id) : groupsRow.foldedIds.concat([zone.id])
                            view.setFolded({ foldedGroups: ids.join(",") })
                        }
                    }
                }
                Text {
                    visible: Core.zones.count === 0
                    text: qsTr("No groups yet. Create them on the Live page.")
                    color: view.textFaintColor
                }
            }
        }
    }

    // ------------------------------------------------------------ utilities
    Component {
        id: clockContent
        Item {
            id: clockItem
            property date now: new Date()
            Timer { interval: 250; running: view.visible; repeat: true; triggeredOnStart: true; onTriggered: parent.now = new Date() }
            Column {
                anchors.centerIn: parent
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: Qt.formatTime(clockItem.now, view.section.seconds === false ? "HH:mm" : "HH:mm:ss")
                    color: view.textColor
                    font.family: Theme.monoFamily
                    font.pixelSize: Math.max(14, Math.min(view.height / 2.6, view.width / (view.section.seconds === false ? 3.4 : 5.2)))
                }
                // the long date gets smaller in a narrow section (it was cut
                // on both sides next to the properties of the edit mode)
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: clockItem.width - 12
                    visible: view.section.date !== false
                    text: clockItem.now.toLocaleDateString(Qt.locale(), Locale.LongFormat)
                    horizontalAlignment: Text.AlignHCenter
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 8
                    elide: Text.ElideRight
                    color: view.textDimColor
                    font.pixelSize: Math.max(10, Math.min(18, view.height / 10))
                }
            }
        }
    }

    // (the timers count in the backend: the same on the phones, and on
    // another page)
    Component {
        id: timerContent
        Item {
            id: timerItem
            readonly property bool countdown: view.section.mode === "countdown"
            readonly property int total: (view.section.minutes || 5) * 60000
            property real elapsed: 0
            readonly property bool running: { Core.surface.timerRevision; return Core.surface.timerRunning(view.sid) }
            readonly property real shown: countdown ? Math.max(0, total - elapsed) : elapsed
            // (at once when it starts, pauses or resets, here or on a phone)
            Connections {
                target: Core.surface
                function onTimersChanged() { timerItem.elapsed = Core.surface.timerElapsed(view.sid) }
            }
            Timer {
                interval: 100; running: view.visible; repeat: true; triggeredOnStart: true
                onTriggered: timerItem.elapsed = Core.surface.timerElapsed(view.sid)
            }
            function format(ms) {
                let s = Math.floor(ms / 1000)
                let h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sec = s % 60
                let pad = (n) => (n < 10 ? "0" : "") + n
                return (h > 0 ? h + ":" + pad(m) : pad(m)) + ":" + pad(sec) + (countdown ? "" : "." + Math.floor((ms % 1000) / 100))
            }
            ColumnLayout {
                anchors.fill: parent
                spacing: 4
                Text {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: timerItem.format(timerItem.shown)
                    color: timerItem.countdown && timerItem.shown <= 0 ? Theme.danger
                         : timerItem.countdown && timerItem.shown < 60000 ? Theme.warning : view.textColor
                    font.family: Theme.monoFamily
                    font.pixelSize: Math.max(14, Math.min(view.height / 3, view.width / 6))
                }
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    AppButton {
                        text: timerItem.running ? qsTr("Pause") : qsTr("Start")
                        iconGlyph: timerItem.running ? Theme.iconPause : Theme.iconPlay
                        highlighted: timerItem.running
                        accentColor: Theme.success
                        enabled: !view.editing
                        onClicked: Core.surface.timerToggle(view.sid)
                    }
                    AppButton {
                        text: qsTr("Reset")
                        iconGlyph: Theme.iconRefresh
                        enabled: !view.editing
                        onClicked: Core.surface.timerReset(view.sid)
                    }
                }
            }
        }
    }

    // the rhythm: GO (the scene buttons start their scenes and mark their
    // rhythm) and Stop (they stop them), as in the top bar (each button
    // shows the rhythm of its scene with steps), and BeatGO. Where there is
    // room: the tempo of the show, a tenth at a time, its TAP (it flashes on
    // the beat) and «On the 1»; with more, where the tempo comes from
    Component {
        id: bpmContent
        ColumnLayout {
            spacing: 6
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 6
                AppButton {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    text: "GO"
                    iconGlyph: Theme.iconPlay
                    iconSize: 15
                    textSize: Theme.fontLarge
                    highlighted: Core.pressMode === "go"
                    accentColor: Theme.success
                    enabled: !view.editing
                    // (always GO or Stop: the one that is on stays on)
                    onClicked: Core.pressMode = "go"
                }
                AppButton {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    text: qsTr("Stop")
                    iconGlyph: Theme.iconStop
                    iconSize: 15
                    textSize: Theme.fontLarge
                    highlighted: Core.pressMode === "stop"
                    accentColor: Theme.danger
                    enabled: !view.editing
                    onClicked: Core.pressMode = "stop"
                }
            }
            RowLayout {
                visible: view.height >= 170
                Layout.fillWidth: true
                spacing: 6
                AppButton {
                    objectName: "tempoLess"
                    text: "−"
                    implicitHeight: 30
                    autoRepeat: true
                    enabled: !view.editing
                    ToolTip.text: qsTr("Corrects the tempo by a tenth of a BPM"); ToolTip.visible: hovered
                    onClicked: Core.nudgeBpm(-0.1)
                }
                Text {
                    objectName: "tempoText"
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: Core.exactBpm.toLocaleString(Qt.locale(), 'f', 1) + " BPM"
                    color: Core.tempo.locked && !Core.tempo.held ? Theme.readableOn(Theme.success, Theme.surface) : view.textColor
                    font { pixelSize: Theme.fontLarge; bold: true }
                }
                AppButton {
                    objectName: "tempoMore"
                    text: "+"
                    implicitHeight: 30
                    autoRepeat: true
                    enabled: !view.editing
                    ToolTip.text: qsTr("Corrects the tempo by a tenth of a BPM"); ToolTip.visible: hovered
                    onClicked: Core.nudgeBpm(0.1)
                }
            }
            RowLayout {
                visible: view.height >= 170
                Layout.fillWidth: true
                spacing: 6
                AppButton {
                    objectName: "tempoTap"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("Tap")
                    implicitHeight: 30
                    highlighted: tapFlash.running
                    enabled: !view.editing
                    onPressed: Core.tapTempo()
                    Timer { id: tapFlash; interval: 120 }
                    Connections {
                        target: Core
                        function onBeat() { tapFlash.restart() }
                    }
                }
                AppButton {
                    objectName: "tempoOne"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("On the 1")
                    implicitHeight: 30
                    enabled: !view.editing
                    ToolTip.text: qsTr("A beat now: the FX at the BPM of the show start again on it, all together"); ToolTip.visible: hovered
                    onPressed: Core.beatOne()
                }
            }
            RowLayout {
                objectName: "tempoSourceRow"
                visible: view.height >= 260
                Layout.fillWidth: true
                spacing: 6
                ComboBox {
                    objectName: "tempoSource"
                    Layout.fillWidth: true
                    implicitHeight: 30
                    readonly property var choices: Core.tempo.sources()
                    model: choices.map(c => c.name)
                    currentIndex: choices.findIndex(c => c.id === Core.tempo.source)
                    enabled: !view.editing
                    ToolTip.text: Core.tempo.status; ToolTip.visible: hovered
                    onActivated: (i) => Core.tempo.source = choices[i].id
                }
                AppButton {
                    objectName: "tempoHold"
                    visible: Core.tempo.source !== "tap"
                    text: qsTr("Hold")
                    implicitHeight: 30
                    highlighted: Core.tempo.held
                    accentColor: Theme.warning
                    enabled: !view.editing
                    ToolTip.text: qsTr("The tempo stays as it is, whatever its source does"); ToolTip.visible: hovered
                    onClicked: Core.tempo.held = !Core.tempo.held
                }
            }
            RowLayout {
                visible: view.height >= 260
                Layout.fillWidth: true
                spacing: 6
                AppButton {
                    objectName: "tempoHalf"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: "÷2"
                    implicitHeight: 30
                    enabled: !view.editing
                    onClicked: Core.tempo.scale(false)
                }
                AppButton {
                    objectName: "tempoTwice"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: "×2"
                    implicitHeight: 30
                    enabled: !view.editing
                    onClicked: Core.tempo.scale(true)
                }
                AppButton {
                    objectName: "tempoHalfBeat"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: "+½"
                    implicitHeight: 30
                    enabled: !view.editing
                    ToolTip.text: qsTr("Moves the beat by half: when the light goes between the beats of the music"); ToolTip.visible: hovered
                    onClicked: Core.tempo.halfBeat()
                }
            }
            AppButton {
                objectName: "musicSwitch"
                visible: Core.music.mapped && view.height >= 170
                Layout.fillWidth: true
                text: qsTr("The music drives the lights")
                implicitHeight: 30
                highlighted: Core.music.on
                accentColor: Theme.success
                enabled: !view.editing
                onClicked: Core.music.on = !Core.music.on
            }
            AppButton {
                Layout.fillWidth: true
                text: "BeatGO"
                implicitHeight: 30
                accentColor: Theme.warning
                enabled: !view.editing
                onPressed: Core.drive.beatGo()
            }
        }
    }

    Component {
        id: notesContent
        Flickable {
            clip: true
            contentHeight: notesText.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            Text {
                id: notesText
                width: parent.width
                text: (view.section.text || "").length ? view.section.text
                      : view.editing ? qsTr("Write the notes in the properties") : ""
                color: (view.section.text || "").length ? view.textColor : view.textFaintColor
                font.pixelSize: view.section.fontSize || 20
                wrapMode: Text.Wrap
                padding: 6
            }
        }
    }

    Component {
        id: runningContent
        ListView {
            id: runningList
            clip: true
            spacing: 3
            property var running: []
            model: running
            Timer {
                interval: 300; running: view.visible; repeat: true; triggeredOnStart: true
                onTriggered: runningList.running = Core.functions.filter(f => Core.effects.isRunning(f.id))
            }
            delegate: Rectangle {
                required property var modelData
                width: runningList.width
                height: 32
                radius: Theme.radiusSmall
                color: Theme.surfaceRaised
                Rectangle { width: 4; height: parent.height - 8; anchors.verticalCenter: parent.verticalCenter; x: 4; radius: 2; color: Theme.functionColor(parent.modelData.type) }
                Text {
                    anchors { left: parent.left; leftMargin: 14; right: stopButton.left; verticalCenter: parent.verticalCenter }
                    text: parent.modelData.name
                    color: Theme.text
                    elide: Text.ElideRight
                }
                AppButton {
                    id: stopButton
                    // (one a fader of the SHOW holds up: only that fader stops it)
                    readonly property bool held: Core.surface.holds(parent.modelData.id)
                    anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
                    implicitHeight: 24
                    iconGlyph: held ? Theme.iconSliders : Theme.iconStop
                    flat: true
                    enabled: !view.editing
                    ToolTip.text: qsTr("A fader holds it up: lower it to stop it")
                    ToolTip.visible: hovered && held
                    onClicked: if (!held) view.surface.stopScene(parent.modelData.id)
                }
            }
            Text {
                anchors.centerIn: parent
                visible: runningList.count === 0
                text: qsTr("Nothing is playing")
                color: view.textFaintColor
            }
        }
    }

    Component {
        id: monitorContent
        Item {
            id: monitor
            property var values: []
            readonly property int universe: view.section.universe || 0
            Timer {
                interval: 120; running: view.visible; repeat: true; triggeredOnStart: true
                onTriggered: monitor.values = Core.io.channelValues(monitor.universe)
            }
            Text {
                id: monitorTitle
                text: qsTr("Universe %1").arg(monitor.universe + 1)
                color: view.textDimColor
                font.pixelSize: 10
            }
            Grid {
                id: levels
                anchors { left: parent.left; right: parent.right; top: monitorTitle.bottom; bottom: parent.bottom; topMargin: 2 }
                columns: 32
                spacing: 1
                readonly property real cw: (width - 31) / 32
                readonly property real ch: (height - 15) / 16
                Repeater {
                    model: 512
                    Rectangle {
                        required property int index
                        width: levels.cw
                        height: levels.ch
                        color: Qt.alpha(Theme.accent, 0.06 + 0.9 * (monitor.values[index] || 0) / 255)
                    }
                }
            }
        }
    }

    Component {
        id: emptyContent
        Item {
            id: emptyItem
            function choose(type) {
                view.surface.selectSection(view.sid)
                Core.surface.updateSection(view.surface.currentPage, view.sid, { type: type })
            }
            // edit mode: what goes in this section, as buttons where they fit
            // (a low or narrow section: one button with them in a menu)
            readonly property bool fits: typeFlow.height <= height
            Flow {
                id: typeFlow
                anchors.centerIn: parent
                width: Math.min(parent.width - 10, 460)
                // (hidden, not invisible: it keeps measuring its height)
                opacity: view.editing && emptyItem.fits ? 1 : 0
                enabled: opacity > 0
                spacing: 6
                Repeater {
                    model: view.surface ? view.surface.sectionTypes : []
                    AppButton {
                        required property var modelData
                        text: modelData.name
                        iconGlyph: modelData.icon
                        implicitHeight: 32
                        onClicked: emptyItem.choose(modelData.type)
                    }
                }
            }
            AppButton {
                id: typeButton
                anchors.centerIn: parent
                width: Math.min(implicitWidth, parent.width - 10)
                visible: view.editing && !emptyItem.fits
                text: qsTr("What it shows") + " ▾"
                iconGlyph: Theme.iconGrid
                onClicked: typeMenu.popupBelow(typeButton)
                // the types with the glyphs of their buttons, what it shows now ticked
                ActionMenu {
                    id: typeMenu
                    Instantiator {
                        model: view.surface ? view.surface.sectionTypes : []
                        delegate: ActionMenuItem {
                            required property var modelData
                            text: modelData.name
                            glyph: modelData.icon
                            selected: modelData.type === view.type
                            onTriggered: emptyItem.choose(modelData.type)
                        }
                        onObjectAdded: (index, object) => typeMenu.insertItem(index, object)
                        onObjectRemoved: (index, object) => typeMenu.removeItem(object)
                    }
                }
            }
        }
    }
}
