/*
  DMX Total Control
  PalettesSection.qml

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
 * (Barra de pestañas · ola 4) A «Paletas» section of the SHOW: the fixture
 * groups above («Sus propias fixtures» first: each palette on the fixtures
 * it was recorded on), the palettes of «Programar» below in big buttons, by
 * class. A button puts its palette on the group chosen or takes it off, live
 * (a palette button of the SHOW: a live edit of the programmer, never its
 * selection, never a recording). The group chosen is live, the same on the
 * phones, never saved.
 */
Item {
    id: root

    property var section: ({})
    property int pageIndex: 0
    property string sid: ""
    property bool editing: false
    /** The section under it (its own background may tint it), and the text
     *  straight on it */
    property color backgroundColor: Theme.surface
    property color textColor: Theme.text
    property color textDimColor: Theme.textDim
    property color textFaintColor: Theme.textFaint

    readonly property int cols: Math.max(1, Math.min(32, section.cols || 4))
    /** One class ("intensity"…), or every one ("") */
    readonly property string kind: section.paletteType || ""
    readonly property int gap: 4
    readonly property real cellWidth: Math.max(1, (area.width - (cols - 1) * gap) / cols)
    readonly property real cellHeight: Math.max(56, Math.min(96, cellWidth * 0.6))

    /** The group the palettes go on now (-1: their own fixtures) */
    readonly property int group: {
        Core.surface.revision
        Core.patch.groups
        // (its properties: «Grupo al empezar» changed)
        section
        return Core.surface.paletteGroup(pageIndex, sid)
    }
    onGroupChanged: Qt.callLater(chips.showChosen)
    Component.onCompleted: Qt.callLater(chips.showChosen)
    /** Its buttons: { id, type, name, code, color, applies, item }. Made
     *  again only when the group chosen, the palettes, the patch or its
     *  properties change, never with the surface (a fader, a chase step): a
     *  button lights by itself (SurfaceButton.active) */
    readonly property var buttons: {
        // (an int: it says it changed only when it did)
        root.group
        Core.patch.groups
        Core.patch.fixturesCount
        // (the palettes changed, without reading them all)
        Core.palettes.revision
        // (its properties: «Clase» changed)
        section
        return Core.surface.paletteButtons(pageIndex, sid)
    }
    readonly property var groupChoices: [{ id: -1, name: qsTr("Its own fixtures") }].concat(Core.patch.groups)

    // the classes, as «Programar» has them
    readonly property var classes: [
        { type: "intensity", name: qsTr("Intensity"), icon: Theme.iconSun, color: Theme.text },
        { type: "position", name: qsTr("Position"), icon: Theme.iconMove, color: Theme.functionColor("EFX") },
        { type: "colour", name: qsTr("Colour"), icon: Theme.iconPalette, color: Theme.category("#ff6a00") },
        { type: "beam", name: qsTr("Beam"), icon: Theme.iconCircle, color: Theme.category("#3d8bfd") },
        { type: "all", name: qsTr("All"), icon: Theme.iconLayers, color: Theme.category("#8e5bd8") }
    ]
    /** The classes shown, each with the places of its buttons in buttons */
    readonly property var shownClasses: {
        const list = []
        for (const c of classes) {
            const places = []
            for (let i = 0; i < buttons.length; i++)
                if (buttons[i].type === c.type)
                    places.push(i)
            if (places.length > 0)
                list.push({ type: c.type, name: c.name, icon: c.icon, color: c.color, places: places })
        }
        return list
    }

    // ------------------------------------------------------------ the groups
    Item {
        id: topRow
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: 30

        Flickable {
            id: chips
            objectName: "paletteChips"
            anchors { left: parent.left; right: removeAll.left; rightMargin: 6; top: parent.top; bottom: parent.bottom }
            clip: true
            contentWidth: chipRow.width
            contentHeight: height
            flickableDirection: Flickable.HorizontalFlick
            interactive: contentWidth > width + 1
            boundsBehavior: Flickable.StopAtBounds
            // (a sign that the row goes on; never in the way of a tap)
            ScrollIndicator.horizontal: ScrollIndicator { active: chips.interactive }
            onWidthChanged: Qt.callLater(chips.showChosen)

            /** The chip of the group chosen in view (chosen at the start, on
             *  a phone, in another view of the section) */
            function showChosen() {
                // (wider now, or fewer groups: never past the end)
                contentX = Math.max(0, Math.min(contentX, contentWidth - width))
                for (let i = 0; i < chipRepeater.count; i++) {
                    const c = chipRepeater.itemAt(i)
                    if (c === null || c.modelData.id !== root.group)
                        continue
                    if (c.x < contentX)
                        contentX = Math.max(0, c.x)
                    else if (c.x + c.width > contentX + width)
                        contentX = Math.max(0, Math.min(contentWidth - width, c.x + c.width - width))
                    return
                }
            }

            Row {
                id: chipRow
                height: chips.height
                spacing: 4
                // (groups added, deleted or renamed)
                onWidthChanged: Qt.callLater(chips.showChosen)
                Repeater {
                    id: chipRepeater
                    model: root.groupChoices
                    AppButton {
                        required property var modelData
                        objectName: "paletteGroup" + modelData.id
                        implicitHeight: 30
                        text: modelData.name
                        highlighted: modelData.id === root.group
                        enabled: !root.editing
                        ToolTip.text: qsTr("The group the palettes go on")
                        ToolTip.visible: hovered
                        ToolTip.delay: 600
                        onClicked: Core.surface.setPaletteGroup(root.pageIndex, root.sid, modelData.id)
                    }
                }
            }
        }
        AppButton {
            id: removeAll
            objectName: "paletteRemoveAll"
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            implicitHeight: 30
            text: qsTr("Remove all")
            enabled: !root.editing && root.buttons.length > 0
            ToolTip.text: qsTr("Take every palette of this section off the chosen group")
            ToolTip.visible: hovered
            ToolTip.delay: 500
            onClicked: Core.surface.releaseSection(root.pageIndex, root.sid)
        }
    }

    // ------------------------------------------------------------ the palettes
    // (by class; scrolls only when they don't fit, and then a press waits a
    // moment: a flick never puts a palette on)
    Flickable {
        id: area
        objectName: "paletteArea"
        anchors { left: parent.left; right: parent.right; top: topRow.bottom; topMargin: 6; bottom: parent.bottom }
        clip: true
        contentWidth: width
        contentHeight: classColumn.height
        interactive: contentHeight > height + 1
        pressDelay: 150
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar { policy: area.contentHeight > area.height + 1 ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

        Column {
            id: classColumn
            width: area.width
            spacing: 8

            Repeater {
                // (by their count: a group chosen, a palette lit or renamed
                // changes them in place; only a class more or less makes them
                // again)
                model: root.shownClasses.length
                delegate: Column {
                    id: block
                    required property int index
                    readonly property var entry: root.shownClasses[index] || ({ places: [] })
                    width: classColumn.width
                    spacing: 4

                    // its title (every class: a title each; one class: none)
                    Row {
                        objectName: "paletteClassTitle"
                        visible: root.kind === ""
                        spacing: 6
                        IconLabel {
                            anchors.verticalCenter: parent.verticalCenter
                            icon: block.entry.icon || ""
                            size: 11
                            color: Theme.readable(block.entry.color || root.textColor, root.backgroundColor)
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: block.entry.name || ""
                            color: root.textDimColor
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.Bold
                            font.capitalization: Font.AllUppercase
                        }
                    }
                    Grid {
                        columns: root.cols
                        spacing: root.gap
                        Repeater {
                            model: block.entry.places.length
                            delegate: Item {
                                id: cell
                                required property int index
                                /** { id, type, name, code, color, applies, item } */
                                readonly property var entry: root.buttons[block.entry.places[index]] || ({})
                                objectName: "palette" + (entry.id || "")
                                width: root.cellWidth
                                height: root.cellHeight

                                // exactly a palette button of the SHOW on the group chosen
                                // (no place in a table: its pad takes no colour from it)
                                SurfaceButton {
                                    objectName: "paletteButton"
                                    anchors.fill: parent
                                    item: cell.entry.item || ({})
                                    editing: root.editing
                                    enabled: cell.entry.applies === true
                                    opacity: enabled ? 1 : 0.35
                                }
                                // (one that goes on no fixture of the group: it says why)
                                HoverHandler {
                                    id: offHover
                                    enabled: cell.entry.applies !== true && !root.editing
                                }
                                ToolTip.text: qsTr("Not for the fixtures of this group")
                                ToolTip.visible: offHover.hovered
                                ToolTip.delay: 400
                            }
                        }
                    }
                }
            }
        }
    }

    Text {
        objectName: "paletteEmpty"
        anchors { left: area.left; right: area.right; verticalCenter: area.verticalCenter; margins: 10 }
        visible: root.buttons.length === 0
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: Core.palettes.palettes.length === 0 ? qsTr("No palettes yet. Record them in Program.")
                                                  : qsTr("No palettes of this kind yet. Record them in Program.")
        color: root.textFaintColor
    }
}
