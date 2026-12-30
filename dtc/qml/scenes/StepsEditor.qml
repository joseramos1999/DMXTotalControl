/*
  DMX Total Control
  StepsEditor.qml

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
 * Steps scene: every step is a look with its fade and hold
 * times. Steps are recorded from the programmer. With several steps
 * selected (Ctrl/Shift+click), changing a time changes all of them.
 */
Panel {
    id: editor

    property var info: ({})
    property var selected: [0]

    readonly property var steps: info.steps || []
    readonly property int current: selected.length ? selected[selected.length - 1] : -1
    readonly property bool beats: !!info.followBpm
    // (another scene: from its first step)
    readonly property int sceneId: info.id !== undefined ? info.id : -1
    onSceneIdChanged: { selected = [0]; list.positionViewAtBeginning() }
    onCurrentChanged: if (current >= 0) list.positionViewAtIndex(current, ListView.Contain)

    function select(index, modifiers) {
        if (modifiers & Qt.ShiftModifier && selected.length) {
            let from = Math.min(current, index), to = Math.max(current, index)
            let s = []
            for (let i = from; i <= to; i++) s.push(i)
            selected = s
        } else if (modifiers & Qt.ControlModifier) {
            let s = selected.slice()
            let i = s.indexOf(index)
            if (i >= 0 && s.length > 1) s.splice(i, 1); else if (i < 0) s.push(index)
            selected = s
        } else {
            selected = [index]
        }
    }

    function setTime(index, which, value) {
        let targets = selected.indexOf(index) >= 0 ? selected : [index]
        Core.effects.setStepTimes(info.id, targets,
                                  which === "fadeIn" ? value : -1,
                                  which === "hold" ? value : -1,
                                  which === "fadeOut" ? value : -1)
    }

    function setWait(index, wait) {
        Core.effects.setStepsWait(info.id, selected.indexOf(index) >= 0 ? selected : [index], wait)
    }

    /** The steps of $rows together before the one at $before; they stay selected */
    function moveRows(rows, before) {
        rows = rows.slice().sort((a, b) => a - b)
        if (!Core.effects.moveSteps(info.id, rows, before))
            return
        const first = before - rows.filter(i => i < before).length
        selected = rows.map((r, i) => first + i)
    }

    onStepsChanged: selected = selected.filter(i => i < steps.length).length
                               ? selected.filter(i => i < steps.length) : (steps.length ? [0] : [])

    title: qsTr("Steps (%1)").arg(steps.length)
    headerItems: [
        AppButton {
            objectName: "addStep"
            text: qsTr("Add step")
            iconGlyph: Theme.iconPlus
            primary: true
            implicitHeight: 28
            enabled: Core.programmer.hasValues
            ToolTip.text: qsTr("The programmer becomes a new step after the selected one")
            ToolTip.visible: hovered
            onClicked: {
                if (Core.effects.addStep(editor.info.id, editor.current))
                    editor.selected = [editor.current + 1]
            }
        },
        AppButton {
            text: qsTr("Save in step")
            iconGlyph: Theme.iconSave
            implicitHeight: 28
            enabled: Core.programmer.hasValues && editor.current >= 0
            ToolTip.text: qsTr("Store the programmer in the selected step")
            ToolTip.visible: hovered
            onClicked: Core.effects.updateStep(editor.info.id, editor.current)
        },
        AppButton {
            text: qsTr("Load step")
            iconGlyph: Theme.iconSliders
            implicitHeight: 28
            enabled: editor.current >= 0
            ToolTip.text: qsTr("Put the selected step in the programmer, to see and change it")
            ToolTip.visible: hovered
            onClicked: Core.effects.loadStep(editor.info.id, editor.current)
        },
        AppButton { objectName: "duplicateStep"; iconGlyph: Theme.iconCopy; flat: true; implicitHeight: 28; enabled: editor.selected.length > 0
                    ToolTip.text: qsTr("Duplicate the selected steps"); ToolTip.visible: hovered
                    onClicked: {
                        const rows = editor.selected, after = Math.max(...rows) + 1
                        if (Core.effects.duplicateSteps(editor.info.id, rows))
                            editor.selected = rows.map((r, i) => after + i)
                    } },
        AppButton { text: "▲"; flat: true; implicitHeight: 28; enabled: editor.selected.length > 0 && Math.min(...editor.selected) > 0
                    ToolTip.text: qsTr("Move the selected steps up (or drag them by their number)"); ToolTip.visible: hovered
                    onClicked: editor.moveRows(editor.selected, Math.min(...editor.selected) - 1) },
        AppButton { text: "▼"; flat: true; implicitHeight: 28; enabled: editor.selected.length > 0 && Math.max(...editor.selected) < editor.steps.length - 1
                    ToolTip.text: qsTr("Move the selected steps down (or drag them by their number)"); ToolTip.visible: hovered
                    onClicked: editor.moveRows(editor.selected, Math.max(...editor.selected) + 2) },
        AppButton { objectName: "deleteStep"; iconGlyph: Theme.iconTrash; flat: true; implicitHeight: 28
                    enabled: editor.selected.length > 0 && editor.selected.length < editor.steps.length
                    ToolTip.text: qsTr("Delete the selected steps"); ToolTip.visible: hovered
                    onClicked: {
                        const first = Math.min(...editor.selected)
                        if (Core.effects.removeSteps(editor.info.id, editor.selected))
                            editor.selected = [Math.min(first, editor.steps.length - 1)]
                    } }
    ]

    ColumnLayout {
        anchors { fill: parent; margins: 8 }
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            spacing: 12
            Text { Layout.preferredWidth: 50; text: "#"; color: Theme.textFaint; font.weight: Font.Bold; font.pixelSize: Theme.fontSmall }
            Text { Layout.preferredWidth: 130; text: qsTr("FADE IN"); color: Theme.textFaint; font.weight: Font.Bold; font.pixelSize: Theme.fontSmall }
            Text { Layout.preferredWidth: 162; text: qsTr("HOLD"); color: Theme.textFaint; font.weight: Font.Bold; font.pixelSize: Theme.fontSmall }
            Text { Layout.preferredWidth: 130; text: qsTr("FADE OUT"); color: Theme.textFaint; font.weight: Font.Bold; font.pixelSize: Theme.fontSmall }
            Text { Layout.fillWidth: true; text: qsTr("CHANNELS ON"); color: Theme.textFaint; font.weight: Font.Bold; font.pixelSize: Theme.fontSmall }
        }

        ListView {
            id: list
            objectName: "stepList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 3
            ScrollBar.vertical: AppScrollBar {}
            KeepPlace { keeps: list; rows: editor.steps.length }
            RowDrag {
                id: stepDrag
                list: list
                onDropped: (from, before) => editor.moveRows(editor.selected.indexOf(from) >= 0 ? editor.selected : [from], before)
            }

            delegate: Rectangle {
                id: row
                required property int index
                objectName: "step" + index
                readonly property var modelData: editor.steps[index] || ({ fadeIn: 0, hold: 0, fadeOut: 0, channels: 0 })
                readonly property bool isSelected: editor.selected.indexOf(index) >= 0
                width: list.width
                height: 44
                // (out of sight while it is dragged: the press is still its own)
                ListView.delayRemove: stepGrip.pressed
                radius: Theme.radiusSmall
                color: isSelected ? Qt.alpha(Theme.accent, 0.18) : Theme.surfaceRaised
                border.color: isSelected ? Theme.accent : Theme.border

                MouseArea {
                    anchors.fill: parent
                    onClicked: (ev) => editor.select(row.index, ev.modifiers)
                    onDoubleClicked: Core.effects.loadStep(editor.info.id, row.index)
                }

                RowLayout {
                    anchors { fill: parent; leftMargin: 10; rightMargin: 10 }
                    spacing: 12
                    Text {
                        Layout.preferredWidth: 50
                        text: row.index + 1
                        color: Theme.text
                        font.family: Theme.monoFamily
                        font.pixelSize: Theme.fontLarge
                        // its number: the grip of the row
                        MouseArea {
                            id: stepGrip
                            objectName: "stepGrip"
                            anchors { fill: parent; topMargin: -10; bottomMargin: -10; leftMargin: -8 }
                            preventStealing: true
                            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                            onPressed: (ev) => stepDrag.press(row.index, stepGrip, ev)
                            onPositionChanged: (ev) => { if (pressed) stepDrag.move(stepGrip, ev) }
                            onReleased: stepDrag.release()
                            onCanceled: stepDrag.cancel()
                            onClicked: (ev) => editor.select(row.index, ev.modifiers)
                            onDoubleClicked: Core.effects.loadStep(editor.info.id, row.index)
                        }
                    }
                    TimeSpin { objectName: "stepFadeIn"; Layout.preferredWidth: 130; beats: editor.beats; engineValue: row.modelData.fadeIn
                               onEdited: (v) => editor.setTime(row.index, "fadeIn", v) }
                    // a hold, or none: the step waits for GO (QLC+ manual chasers)
                    RowLayout {
                        // (a layout fills the width by default)
                        Layout.fillWidth: false
                        Layout.preferredWidth: 162
                        Layout.maximumWidth: 162
                        spacing: 4
                        TimeSpin { Layout.preferredWidth: 130; visible: !row.modelData.waits; beats: editor.beats; engineValue: row.modelData.hold
                                   onEdited: (v) => editor.setTime(row.index, "hold", v) }
                        Text {
                            Layout.preferredWidth: 130
                            visible: !!row.modelData.waits
                            text: qsTr("Until GO")
                            color: Theme.accent
                            font.weight: Font.DemiBold
                            horizontalAlignment: Text.AlignHCenter
                        }
                        AppButton {
                            text: "∞"
                            flat: true
                            implicitHeight: 28
                            implicitWidth: 28
                            highlighted: !!row.modelData.waits
                            ToolTip.text: row.modelData.waits ? qsTr("Back to a timed hold")
                                                              : qsTr("Wait for GO: the step holds until the next one is asked for")
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                            onClicked: editor.setWait(row.index, !row.modelData.waits)
                        }
                    }
                    TimeSpin { Layout.preferredWidth: 130; beats: editor.beats; engineValue: row.modelData.fadeOut
                               onEdited: (v) => editor.setTime(row.index, "fadeOut", v) }
                    // the channels on, and the palettes its values come from
                    RowLayout {
                        id: channelsCell
                        Layout.fillWidth: true
                        spacing: 6
                        readonly property var palettes: row.modelData.palettes || []
                        Text { Layout.preferredWidth: 26; text: row.modelData.channels; color: Theme.textDim; font.family: Theme.monoFamily }
                        IconLabel {
                            visible: channelsCell.palettes.length > 0
                            icon: Theme.iconPalette
                            size: 11
                            color: Theme.textDim
                            ToolTip.text: qsTr("Uses %1: when they change, the step changes too").arg(channelsCell.palettes.join(", "))
                            ToolTip.visible: paletteHover.hovered
                            HoverHandler { id: paletteHover }
                        }
                        // (always there, empty without palettes: it takes the rest of the row)
                        Text {
                            Layout.fillWidth: true
                            text: channelsCell.palettes.join(", ")
                            color: Theme.textDim
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("Double click a step to load it in the programmer. Ctrl/Shift+click selects several steps, to change their times, move, copy or delete them together.")
            color: Theme.textFaint
            font.pixelSize: Theme.fontSmall
        }
    }
}
