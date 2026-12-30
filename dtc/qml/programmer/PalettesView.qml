/*
  DMX Total Control
  PalettesView.qml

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
 * The palettes: intensity, position, colour and beam, and "all" palettes
 * that keep every value at once.
 * "+" records the values of the selection; a click puts a palette on the
 * selection. The scenes recorded with a palette follow it when it changes.
 * A palette recorded on several fixtures of one type is a fan: the others
 * share it out in the order of the selection. One recorded with Follow keeps
 * the point: it follows the heads when they move on the plan.
 */
Item {
    id: view

    // a kind of palette inside a sentence: in lower case, but German nouns keep their capital
    function inText(name) { return Qt.uiLanguage.indexOf("de") === 0 ? name : name.toLowerCase() }

    readonly property var types: [
        { type: "intensity", name: qsTr("Intensity"), word: "INT", icon: Theme.iconSun, color: Theme.text },
        { type: "position", name: qsTr("Position"), word: "POS", icon: Theme.iconMove, color: Theme.functionColor("EFX") },
        { type: "colour", name: qsTr("Colour"), word: "COL", icon: Theme.iconPalette, color: Theme.category("#ff6a00") },
        { type: "beam", name: qsTr("Beam"), word: "BEAM", icon: Theme.iconCircle, color: Theme.category("#3d8bfd") },
        { type: "all", name: qsTr("All"), word: "PAL", icon: Theme.iconLayers, color: Theme.category("#8e5bd8") }
    ]
    readonly property bool hasSelection: Core.programmer.selection.length > 0
    property string notice: ""

    function say(text) {
        notice = text
        noticeTimer.restart()
    }

    Timer { id: noticeTimer; interval: 3000; onTriggered: view.notice = "" }

    // (each pool as wide as two palettes, at least: in a narrow window they go by)
    Flickable {
        id: poolsView
        objectName: "palettePools"
        anchors.fill: parent
        contentWidth: Math.max(width, view.types.length * 202 - 8)
        contentHeight: height
        clip: true
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentWidth > width
        ScrollBar.horizontal: AppScrollBar {}
        SideWheel { scrolls: poolsView }

        RowLayout {
            width: poolsView.contentWidth
            height: poolsView.height - (poolsView.interactive ? 12 : 0)
            spacing: 8

            Repeater {
                model: view.types

                // one pool of palettes
                Rectangle {
                    id: pool
                    required property var modelData
                    readonly property var palettes: Core.palettes.palettes.filter(p => p.type === modelData.type)
                    readonly property int recordable: Core.palettes.recordable[modelData.type] || 0
                    // (every attribute: "the all values" doesn't read)
                    readonly property bool isAll: modelData.type === "all"

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1000
                    radius: Theme.radius
                    color: Theme.background
                    border.color: Theme.border

                    ColumnLayout {
                        anchors { fill: parent; margins: 8 }
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            IconLabel { icon: pool.modelData.icon; size: 12; color: Theme.readable(pool.modelData.color, Theme.background) }
                            Text {
                                Layout.fillWidth: true
                                text: pool.modelData.name
                                color: Theme.text
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                            }
                            AppButton {
                                iconGlyph: Theme.iconPlus
                                text: pool.width >= 240 ? qsTr("Record") : ""
                                // (a narrow pool: the icon, so its name shows)
                                implicitHeight: 26
                                enabled: pool.recordable > 0
                                ToolTip.text: pool.isAll
                                    ? (pool.recordable > 0 ? qsTr("Record every value of the selection, except the maintenance channels, as a new palette")
                                                           : qsTr("Set some values on the selection first"))
                                    : pool.recordable > 0
                                    ? qsTr("Record the %1 values of the selection as a new palette").arg(view.inText(pool.modelData.name))
                                    : qsTr("Set some %1 values on the selection first").arg(view.inText(pool.modelData.name))
                                ToolTip.visible: hovered
                                ToolTip.delay: 400
                                onClicked: {
                                    const id = Core.palettes.record(pool.modelData.type)
                                    if (id > 0)
                                        view.say(qsTr("Recorded %1: the scenes you record now follow it").arg(Core.palettes.palette(id).name))
                                }
                            }
                        }

                        Flickable {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            contentHeight: tiles.height
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: AppScrollBar {}

                            Flow {
                                id: tiles
                                width: parent.width
                                spacing: 6

                                Repeater {
                                    model: pool.palettes

                                    Rectangle {
                                        id: tile
                                        required property var modelData
                                        // on the selection: 2 all of it, 1 some
                                        readonly property int level: Core.palettes.states[String(modelData.id)] || 0
                                        readonly property color swatch: modelData.color.length > 0 ? modelData.color : pool.modelData.color
                                        // a wide swatch: a colour palette, or an "all" palette with a colour
                                        readonly property bool wide: pool.modelData.type === "colour" || (pool.isAll && modelData.color.length > 0)

                                        width: Math.max(86, (tiles.width - 6) / 2)
                                        height: 54
                                        radius: Theme.radiusSmall
                                        color: level === 2 ? Qt.alpha(Theme.accent, 0.35)
                                             : tileMouse.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised
                                        border.color: level > 0 ? Theme.accent : Theme.border
                                        border.width: level > 0 ? 2 : 1

                                        // the colour of the palette, or of its type
                                        Rectangle {
                                            anchors { left: parent.left; top: parent.top; bottom: parent.bottom; margins: 4 }
                                            width: tile.wide ? 14 : 4
                                            radius: 3
                                            color: tile.swatch
                                            opacity: Theme.lightLevel
                                            border.color: Theme.edgeFor(tile.swatch, tile.color)
                                        }
                                        Text {
                                            anchors { right: parent.right; top: parent.top; margins: 5 }
                                            text: pool.modelData.word + " " + tile.modelData.number
                                            color: Theme.textFaint
                                            font.family: Theme.monoFamily
                                            font.pixelSize: 9
                                        }
                                        Text {
                                            anchors { left: parent.left; right: parent.right; bottom: parent.bottom
                                                      leftMargin: tile.wide ? 24 : 14; rightMargin: 6; bottomMargin: 6 }
                                            text: tile.modelData.name
                                            color: Theme.text
                                            font.pixelSize: Theme.fontSmall + 1
                                            font.weight: Font.DemiBold
                                            elide: Text.ElideRight
                                        }
                                        // used by scenes: they follow it
                                        IconLabel {
                                            visible: tile.modelData.scenes > 0
                                            anchors { left: parent.left; top: parent.top; leftMargin: tile.wide ? 24 : 14; topMargin: 6 }
                                            icon: Theme.iconLink
                                            size: 9
                                            color: Theme.textFaint
                                        }

                                        // it aims at a point of the plan
                                        IconLabel {
                                            visible: tile.modelData.aims
                                            anchors { left: parent.left; top: parent.top; topMargin: 6
                                                      leftMargin: (tile.wide ? 24 : 14) + (tile.modelData.scenes > 0 ? 14 : 0) }
                                            icon: Theme.iconTarget
                                            size: 9
                                            color: tile.modelData.unreached > 0 ? Theme.warning : Theme.textFaint
                                        }

                                        MouseArea {
                                            id: tileMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                                            cursorShape: Qt.PointingHandCursor
                                            // (not over its menu: that one opens beside the pointer)
                                            ToolTip.visible: containsMouse && !paletteMenu.visible
                                            ToolTip.delay: 700
                                            ToolTip.text: qsTr("%1 — recorded on %n fixture(s)", "", tile.modelData.fixtures).arg(tile.modelData.name)
                                                          + (tile.modelData.spread > 0 ? "\n" + qsTr("Spread over %n more fixture(s)", "", tile.modelData.spread) : "")
                                                          + (tile.modelData.aims ? "\n" + qsTr("Aims at a point of the plan: it follows its heads when they move") : "")
                                                          + (tile.modelData.unreached > 0 ? "\n" + qsTr("%n head(s) can't reach the point", "", tile.modelData.unreached) : "")
                                                          + (tile.modelData.scenes > 0 ? "\n" + qsTr("Used by %n scene(s): they change with it", "", tile.modelData.scenes) : "")
                                                          + "\n" + qsTr("Click: on the selection · Right click: update, load, rename…")
                                            onClicked: (mouse) => {
                                                if (mouse.button === Qt.RightButton) {
                                                    paletteMenu.palette = tile.modelData
                                                    paletteMenu.kind = pool.modelData
                                                    paletteMenu.popupAt(tileMouse, mouse.x, mouse.y)
                                                } else if (!view.hasSelection) {
                                                    view.say(qsTr("Select fixtures first"))
                                                } else if (Core.palettes.apply(tile.modelData.id) === 0) {
                                                    view.say(qsTr("%1 doesn't apply to the selected fixtures").arg(tile.modelData.name))
                                                }
                                            }
                                        }

                                        MapTarget { target: ({ target: "palette", paletteId: tile.modelData.id, groupId: -1 }) }
                                    }
                                }
                            }

                            Text {
                                anchors { left: parent.left; right: parent.right; top: parent.top; topMargin: 8 }
                                visible: pool.palettes.length === 0
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.WordWrap
                                text: pool.isAll ? qsTr("Set the look of the selection and press Record: the palette keeps every value")
                                                 : qsTr("Set the %1 of the selection and press Record").arg(view.inText(pool.modelData.name))
                                color: Theme.textFaint
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }
                }
            }
        }
    }

    // what just happened
    Rectangle {
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 6 }
        visible: view.notice.length > 0
        width: noticeText.implicitWidth + 24
        height: 30
        radius: 15
        color: Theme.surfaceRaised
        border.color: Theme.borderStrong
        Text {
            id: noticeText
            anchors.centerIn: parent
            text: view.notice
            color: Theme.text
            font.pixelSize: Theme.fontSmall
        }
    }

    /** The menu of a palette (a right click on its tile): the palette at the
     *  top (the glyph of its kind, its code and name, as the tile has them),
     *  putting it on the selection, recording it again, then its name, its
     *  number and deleting it */
    ActionMenu {
        id: paletteMenu
        property var palette: ({})
        /** Its kind (an entry of view.types: its glyph and colour) */
        property var kind: view.types[0]
        readonly property bool recordable: (Core.palettes.recordable[palette.type] || 0) > 0

        // the colour of the palette, or of its kind (the stripe of the tile)
        MenuHeader {
            glyph: paletteMenu.kind.icon
            glyphColor: Theme.readable(paletteMenu.kind.color, Theme.surfaceRaised)
            ringColor: paletteMenu.palette.color ? paletteMenu.palette.color : paletteMenu.kind.color
            number: paletteMenu.palette.code || ""
            title: paletteMenu.palette.name || ""
            // (the scenes that use it change with Update and Record over it)
            subtitle: {
                const p = paletteMenu.palette
                const parts = [qsTr("%n fixture(s)", "", p.fixtures || 0)]
                if (p.scenes > 0)
                    parts.push(qsTr("used by %n scene(s)", "", p.scenes))
                return parts.join(" · ")
            }
        }
        ActionMenuItem {
            text: qsTr("Apply to the selection")
            glyph: Theme.iconSelect
            enabled: view.hasSelection
            hint: enabled ? "" : qsTr("Select fixtures first")
            onTriggered: Core.palettes.apply(paletteMenu.palette.id)
        }
        ActionMenuItem {
            text: qsTr("Load its fixtures in the programmer")
            glyph: Theme.iconSliders
            onTriggered: Core.palettes.load(paletteMenu.palette.id)
        }
        // a fan (two fixtures of a type at least): the fixtures it was not
        // recorded on take new places, in the order of the selection
        ActionMenuItem {
            text: qsTr("Spread again over the selection")
            glyph: Theme.iconArrowsH
            enabled: view.hasSelection && paletteMenu.palette.fan === true
            onTriggered: {
                if (Core.palettes.spreadAgain(paletteMenu.palette.id) > 0)
                    view.say(qsTr("%1 spread again over the selection: the scenes that use it changed too").arg(paletteMenu.palette.name))
            }
        }
        MenuSection {}
        // (the glyph of the Update buttons of the cues)
        ActionMenuItem {
            text: qsTr("Update with the programmer")
            glyph: Theme.iconSave
            enabled: paletteMenu.recordable
            onTriggered: {
                if (Core.palettes.update(paletteMenu.palette.id))
                    view.say(qsTr("%1 updated: the scenes that use it changed too").arg(paletteMenu.palette.name))
            }
        }
        ActionMenuItem {
            text: qsTr("Record over it")
            glyph: Theme.iconRecord
            enabled: paletteMenu.recordable
            onTriggered: {
                const palette = paletteMenu.palette
                confirm.ask(qsTr("Record over “%1”?").arg(palette.name),
                            qsTr("What it has now is lost, and the scenes and cuelists that use it change too."), text, () => {
                    if (Core.palettes.replace(palette.id))
                        view.say(qsTr("%1 recorded again: the scenes that use it changed too").arg(palette.name))
                })
            }
        }
        MenuSection {}
        ActionMenuItem {
            text: qsTr("Rename…")
            glyph: Theme.iconPen
            onTriggered: {
                const id = paletteMenu.palette.id
                prompt.ask(qsTr("Rename palette"), paletteMenu.palette.name, (name) => Core.palettes.rename(id, name))
            }
        }
        ActionMenuItem {
            text: qsTr("Change its number…")
            // (the glyph of Number… of a cue)
            glyph: Theme.iconPen
            onTriggered: {
                const id = paletteMenu.palette.id
                prompt.ask(qsTr("Number of the palette"), String(paletteMenu.palette.number), (text) => {
                    const error = Core.palettes.setNumber(id, parseInt(text))
                    if (error.length > 0)
                        view.say(error)
                })
            }
        }
        // (the scenes that use it keep its values)
        MenuSection {}
        ActionMenuItem {
            text: qsTr("Delete")
            glyph: Theme.iconTrash
            danger: true
            onTriggered: {
                const palette = paletteMenu.palette
                confirm.ask(qsTr("Delete the palette “%1”?").arg(palette.name),
                            qsTr("The scenes and cuelists that use it keep its values, but no longer change with it."),
                            text, () => Core.palettes.remove(palette.id))
            }
        }
    }

    ConfirmDialog { id: confirm }
    TextPrompt { id: prompt }
}
