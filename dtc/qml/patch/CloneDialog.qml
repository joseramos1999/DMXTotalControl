/*
  DMX Total Control
  CloneDialog.qml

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

/** «Copiar la programación de…»: the fixtures selected do the same as the ones
 *  chosen here (Core.clone.copy) */
Popup {
    id: dialog

    /** The ones that take it, and the ones it comes from, one to one */
    property var takers: []
    property var from: []
    /** What was copied (null: not yet) */
    property var done: null
    readonly property var plan: done !== null ? done
                                              : visible && from.length > 0 ? Core.clone.preview(from, takers) : null
    /** The groups and the fixtures it can come from: { name, detail, ids } */
    property var rows: []

    function edit(ids) {
        takers = ids
        from = []
        done = null
        const free = Core.patch.fixtures.filter(f => ids.indexOf(f.id) < 0)
        const groups = Core.patch.groups.map(g => ({ name: g.name, detail: qsTr("Group"),
                                                     ids: g.fixtures.filter(id => free.some(f => f.id === id)) }))
        rows = groups.filter(g => g.ids.length > 0).concat(free.map(f => ({
            name: (f.number > 0 ? f.number + " · " : "") + f.name, detail: f.model.length > 0 ? f.model : f.type, ids: [f.id]
        })))
        open()
    }
    function choose(ids, on) {
        from = on ? from.concat(ids.filter(id => from.indexOf(id) < 0)) : from.filter(id => ids.indexOf(id) < 0)
    }
    function nameOf(id) {
        const fixture = Core.patch.fixtures.find(f => f.id === id)
        return fixture ? fixture.name : ""
    }
    /** Who takes from whom: the first ones */
    function pairsText() {
        const shown = takers.slice(0, 4).map((id, i) => nameOf(id) + " ← " + nameOf(from[i % from.length]))
        return shown.join(" · ") + (takers.length > 4 ? " · …" : "")
    }
    /** What $plan leaves out */
    function leftText(plan) {
        const parts = []
        if (plan.lost.length > 0)
            parts.push(Theme.lostText(plan.lost))
        if (plan.skipped > 0)
            parts.push(qsTr("%n fixture(s) left out: a protected special effect, or a fixture without its definition, only takes it from one of its own type", "", plan.skipped))
        if (plan.others > 0)
            parts.push(Theme.notCopied(plan.others))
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
            text: qsTr("Copy programming to %n fixture(s)", "", dialog.takers.length)
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("The fixtures selected in the Patch will do the same as the ones you choose here, in the scenes, cues, palettes and FX these are in. What they had there goes.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
        ListView {
            id: list
            objectName: "cloneSources"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 260)
            visible: dialog.done === null
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar {}
            model: dialog.rows
            delegate: RowLayout {
                id: rowItem
                required property var modelData
                width: ListView.view.width - 12
                spacing: 8
                CheckBox {
                    objectName: "clone " + rowItem.modelData.name
                    Layout.fillWidth: true
                    text: rowItem.modelData.name
                    checked: rowItem.modelData.ids.every(id => dialog.from.indexOf(id) >= 0)
                    onToggled: dialog.choose(rowItem.modelData.ids, checked)
                }
                Text {
                    text: rowItem.modelData.detail
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }
        }
        Text {
            Layout.fillWidth: true
            visible: dialog.from.length > 0
            wrapMode: Text.WordWrap
            text: dialog.from.length > 0 ? dialog.pairsText() : ""
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
        Text {
            objectName: "clonePlan"
            Layout.fillWidth: true
            visible: dialog.plan !== null
            wrapMode: Text.WordWrap
            text: {
                if (dialog.plan === null)
                    return ""
                const n = dialog.plan.scenes + dialog.plan.cuelists
                return n === 0 ? qsTr("The ones chosen aren't in any scene or cuelist.")
                     : dialog.done !== null ? qsTr("Copied in %n scene(s) or cuelist(s).", "", n)
                                            : Theme.willChange(dialog.plan)
            }
            color: Theme.text
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            wrapMode: Text.WordWrap
            text: dialog.plan !== null ? dialog.leftText(dialog.plan) : ""
            color: Theme.warning
            font.pixelSize: Theme.fontSmall
        }

        RowLayout {
            Layout.fillWidth: true
            AppButton {
                objectName: "cloneUndo"
                visible: dialog.done !== null
                text: qsTr("Undo")
                iconGlyph: Theme.iconUndo
                onClicked: { Core.clone.undo(); dialog.close() }
            }
            Item { Layout.fillWidth: true }
            AppButton { text: dialog.done !== null ? qsTr("Close") : qsTr("Cancel"); onClicked: dialog.close() }
            AppButton {
                id: acceptButton
                objectName: "cloneAccept"
                visible: dialog.done === null
                text: qsTr("Copy")
                primary: true
                enabled: dialog.plan !== null && dialog.plan.scenes + dialog.plan.cuelists > 0
                onClicked: dialog.done = Core.clone.copy(dialog.from, dialog.takers)
            }
        }
    }
}
