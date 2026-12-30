/*
  DMX Total Control
  ChangeFixtureDialog.qml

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

/** «Cambiar fixture…»: the fixtures selected are another model, or mode, from
 *  now on, and go on doing what they did (Core.clone.change) */
Popup {
    id: dialog

    /** The ones that change (as Core.patch.fixtures has them) */
    property var fixtures: []
    readonly property var ids: fixtures.map(f => f.id)
    property string manufacturer: ""
    property string model: ""
    property string mode: ""
    /** What was done (null: not yet) */
    property var done: null
    readonly property var plan: done !== null ? done
                                              : visible && model.length > 0 ? Core.clone.changePreview(ids, manufacturer, model, mode) : null
    readonly property bool possible: plan !== null && plan.error === undefined

    function edit(list) {
        fixtures = list
        model = ""
        done = null
        pick()
    }
    function pick() {
        picker.open()
        // (another mode of the same one: ready to choose)
        const one = fixtures[0]
        if (model.length > 0) {
            picker.choose(manufacturer, model)
            picker.chooseMode(mode)
        } else if (one.editableMode && fixtures.every(f => f.manufacturer === one.manufacturer && f.model === one.model)) {
            picker.choose(one.manufacturer, one.model)
            picker.chooseMode(one.mode)
        }
    }
    /** The first ones of $names, each one once */
    function some(names) {
        const each = names.filter((n, i) => names.indexOf(n) === i)
        return each.slice(0, 3).join(", ") + (each.length > 3 ? "…" : "")
    }
    /** What to know before (or after) it */
    function notes() {
        const parts = []
        if (plan.moved > 0)
            parts.push(qsTr("%n fixture(s) go to another address: with more channels they don't fit where they are.", "", plan.moved))
        if (plan.lost.length > 0)
            parts.push(Theme.lostText(plan.lost))
        if (plan.taken > 0)
            parts.push(qsTr("%n protected special effect(s) start without programming: another model may fire with other values.", "", plan.taken))
        return parts.join("\n")
    }

    // (another show: they aren't there any more)
    Connections {
        target: Core.clone
        function onForgotten() { dialog.close() }
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 520
    modal: true
    focus: true
    // (a click outside doesn't lose what was typed)
    closePolicy: Popup.CloseOnEscape
    padding: 18

    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    contentItem: ColumnLayout {
        spacing: 12
        focus: true
        Keys.onReturnPressed: Theme.accept(acceptButton)
        Keys.onEnterPressed: Theme.accept(acceptButton)

        Text {
            text: qsTr("Change %n fixture(s)", "", dialog.fixtures.length)
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("They go on doing what they did: the scenes, cues, palettes, FX and limits pass to the new channels by what each one does.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
        Text {
            objectName: "changeTypes"
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: dialog.some(dialog.fixtures.map(f => (f.model.length > 0 ? f.model : f.type) + (f.mode.length > 0 ? " · " + f.mode : "")))
                  + "  →  " + dialog.model + (dialog.mode.length > 0 ? " · " + dialog.mode : "")
            color: Theme.text
            font.weight: Font.DemiBold
        }
        Text {
            objectName: "changePlan"
            Layout.fillWidth: true
            visible: dialog.plan !== null
            wrapMode: Text.WordWrap
            text: {
                if (dialog.plan === null)
                    return ""
                if (!dialog.possible)
                    return dialog.plan.error
                const n = dialog.plan.scenes + dialog.plan.cuelists
                return n === 0 ? qsTr("No scene or cuelist needs a change.")
                     : dialog.done !== null ? qsTr("Changed, with %n scene(s) or cuelist(s).", "", n) : Theme.willChange(dialog.plan)
            }
            color: dialog.possible ? Theme.text : Theme.danger
        }
        Text {
            objectName: "changeNotes"
            Layout.fillWidth: true
            visible: text.length > 0
            wrapMode: Text.WordWrap
            text: dialog.possible ? dialog.notes() : ""
            color: Theme.warning
            font.pixelSize: Theme.fontSmall
        }

        RowLayout {
            Layout.fillWidth: true
            AppButton {
                objectName: "changeUndo"
                visible: dialog.done !== null && dialog.possible
                text: qsTr("Undo")
                iconGlyph: Theme.iconUndo
                onClicked: { Core.clone.undo(); dialog.close() }
            }
            AppButton {
                visible: dialog.done === null
                text: qsTr("Choose another…")
                onClicked: dialog.pick()
            }
            Item { Layout.fillWidth: true }
            AppButton { text: dialog.done !== null ? qsTr("Close") : qsTr("Cancel"); onClicked: dialog.close() }
            AppButton {
                id: acceptButton
                objectName: "changeAccept"
                visible: dialog.done === null
                text: qsTr("Change")
                primary: true
                enabled: dialog.possible
                onClicked: dialog.done = Core.clone.change(dialog.ids, dialog.manufacturer, dialog.model, dialog.mode)
            }
        }
    }

    AddFixtureDialog {
        id: picker
        objectName: "changePicker"
        pickOnly: true
        pickToChange: true
        pickFor: dialog.some(dialog.fixtures.map(f => f.name))
        onPicked: (maker, model, mode) => {
            // (worked out once, with the three of them)
            dialog.model = ""
            dialog.manufacturer = maker
            dialog.mode = mode
            dialog.model = model
            dialog.open()
        }
    }
}
