/*
  DMX Total Control
  LiveUpdateDialog.qml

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

/** «Actualizar lo que suena»: what plays and has something the programmer
 *  changes, to choose what is updated */
Popup {
    id: dialog

    property var rows: []
    property int leftOut: 0
    /** The keys of the rows chosen */
    property var chosen: []
    readonly property bool withCue: rows.some(r => r.kind === "cue" && chosen.indexOf(r.key) >= 0)

    signal updated(string text)

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 520
    modal: true
    focus: true
    // (a click outside doesn't lose what was typed)
    closePolicy: Popup.CloseOnEscape
    padding: 18

    function ask() {
        const offer = Core.liveUpdate.offer()
        rows = offer.rows
        leftOut = offer.left
        // what the stage shows now; the palettes change other scenes too:
        // only by hand
        chosen = rows.filter(r => r.top > 0).map(r => r.key)
        cueOnlyCheck.checked = false
        open()
    }
    function choose(key, on) {
        chosen = on ? chosen.concat([key]) : chosen.filter(k => k !== key)
    }
    function titleOf(row) {
        return row.kind === "cue" ? qsTr("Cue %1 of %2").arg(row.cue + (row.cueName ? " · " + row.cueName : "")).arg(row.name)
             : row.kind === "palette" ? row.code + " · " + row.name : row.name
    }
    function detailOf(row) {
        let parts = []
        if (row.group)
            parts.push(row.group)
        if (row.channels > 0)
            parts.push(qsTr("%n channel(s)", "", row.channels))
        if (row.fx > 0)
            parts.push(qsTr("%n FX", "", row.fx))
        if (row.held > 0)
            parts.push(qsTr("%n head(s) held", "", row.held))
        if (row.kind === "palette")
            parts.push(qsTr("changes all that use it: %n scene(s) or cuelist(s)", "", row.uses))
        else if (row.top === 0)
            parts.push(qsTr("another one shows over it"))
        return parts.join(" · ")
    }
    function accept() {
        const all = rows
        const result = Core.liveUpdate.apply(chosen, cueOnlyCheck.checked)
        close()
        const names = all.filter(r => result.done.indexOf(r.key) >= 0).map(r => titleOf(r))
        if (names.length === 0) {
            dialog.updated(qsTr("Nothing was updated: what was playing has changed since"))
            return
        }
        dialog.updated(qsTr("Updated: %1").arg(names.join(", ")))
        // (something is left out: it isn't recorded anywhere)
        if (Core.settings.clearAfterRecord && result.all)
            Core.programmer.clear()
    }

    background: Rectangle {
        radius: Theme.radius
        color: Theme.surface
        border.color: Theme.borderStrong
    }

    contentItem: ColumnLayout {
        spacing: 12
        focus: true
        Keys.onReturnPressed: Theme.accept(acceptButton)
        Keys.onEnterPressed: Theme.accept(acceptButton)
        Text {
            text: qsTr("Update what is playing")
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
        }
        Text {
            Layout.fillWidth: true
            text: dialog.rows.length > 0 ? qsTr("What plays and has what you changed. Each one gets only the channels and the FX it already has.")
                                         : dialog.leftOut > 0 ? qsTr("Nothing that plays has what you changed. Record it to keep it.")
                                                              : qsTr("What plays already has all that you changed.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        ListView {
            id: list
            objectName: "updateRows"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 320)
            visible: count > 0
            clip: true
            spacing: 6
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar {}
            model: dialog.rows
            delegate: RowLayout {
                id: rowItem
                required property var modelData
                width: ListView.view.width - 12
                spacing: 8
                CheckBox {
                    objectName: "update " + rowItem.modelData.kind
                    checked: dialog.chosen.indexOf(rowItem.modelData.key) >= 0
                    onToggled: dialog.choose(rowItem.modelData.key, checked)
                    Accessible.name: dialog.titleOf(rowItem.modelData)
                }
                IconLabel {
                    icon: rowItem.modelData.kind === "palette" ? Theme.iconPalette : Theme.typeIcon(rowItem.modelData.type)
                    size: 14
                    color: rowItem.modelData.kind === "palette" ? Theme.textDim : Theme.functionColor(rowItem.modelData.type)
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Text {
                        Layout.fillWidth: true
                        text: dialog.titleOf(rowItem.modelData)
                        color: Theme.text
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.fillWidth: true
                        text: dialog.detailOf(rowItem.modelData)
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
        CheckBox {
            id: cueOnlyCheck
            objectName: "updateCueOnly"
            visible: dialog.withCue
            text: qsTr("Only these cues (the next ones keep their look)")
        }
        Text {
            Layout.fillWidth: true
            visible: dialog.leftOut > 0 && dialog.rows.length > 0
            text: qsTr("Not in anything that plays, it stays in the programmer: %n channel(s) or FX", "", dialog.leftOut)
            color: Theme.warning
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            AppButton { text: dialog.rows.length > 0 ? qsTr("Cancel") : qsTr("Close"); onClicked: dialog.close() }
            AppButton {
                id: acceptButton
                objectName: "updateAccept"
                visible: dialog.rows.length > 0
                text: qsTr("Update")
                iconGlyph: Theme.iconSave
                primary: true
                enabled: dialog.chosen.length > 0
                onClicked: dialog.accept()
            }
        }
    }
}
