/*
  DMX Total Control
  DuplicateDialog.qml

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

/** «Duplicar…»: copies of the fixtures selected (Core.clone.duplicate) */
Popup {
    id: dialog

    property var fixtureIds: []

    /** $ids: the new fixtures */
    signal duplicated(var ids, string text)

    /** $fixtures: rows of Core.patch.fixtures, in the order of the selection */
    function edit(fixtures) {
        fixtureIds = fixtures.map(f => f.id)
        // after the last one of them
        const end = fixtures.reduce((last, f) => Math.max(last, f.universe * 512 + f.address - 1 + f.channels), 0)
        copiesSpin.value = 1
        universeSpin.value = Math.floor(end / 512) + 1
        addressSpin.value = end % 512 + 1
        errorText.text = ""
        open()
        Theme.edit(copiesSpin)
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 420
    modal: true
    // (a click outside doesn't lose what was typed)
    closePolicy: Popup.CloseOnEscape
    padding: 18

    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    contentItem: ColumnLayout {
        spacing: 12
        Keys.onReturnPressed: Theme.accept(acceptButton)
        Keys.onEnterPressed: Theme.accept(acceptButton)

        Text {
            text: qsTr("Duplicate %n fixture(s)", "", dialog.fixtureIds.length)
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("The copies go to the next free addresses from the one given, beside their fixtures on the plan and in the same groups.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 10
            rowSpacing: 10

            Text { text: qsTr("Copies"); color: Theme.textDim }
            SpinBox { id: copiesSpin; objectName: "duplicateCopies"; Layout.fillWidth: true; from: 1; to: 100; editable: true }
            Text { text: qsTr("Universe"); color: Theme.textDim }
            SpinBox { id: universeSpin; Layout.fillWidth: true; from: 1; to: 128; editable: true }
            Text { text: qsTr("Start address"); color: Theme.textDim }
            SpinBox { id: addressSpin; Layout.fillWidth: true; from: 1; to: 512; editable: true }
        }
        CheckBox {
            id: programmingCheck
            objectName: "duplicateProgramming"
            text: qsTr("Copy their programming too")
            checked: true
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            visible: programmingCheck.checked
            text: qsTr("The copies do the same as their fixtures in the scenes, cues, palettes and FX.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }

        Text {
            id: errorText
            Layout.fillWidth: true
            visible: text.length > 0
            wrapMode: Text.WordWrap
            color: Theme.danger
        }

        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("Cancel"); onClicked: dialog.close() }
            AppButton {
                id: acceptButton
                objectName: "duplicateAccept"
                text: qsTr("Duplicate")
                primary: true
                onClicked: {
                    commitEdits()
                    const result = Core.clone.duplicate(dialog.fixtureIds, copiesSpin.value, universeSpin.value - 1,
                                                        addressSpin.value, programmingCheck.checked)
                    if (result.ids.length === 0) {
                        errorText.text = Core.patch.lastError()
                        return
                    }
                    dialog.close()
                    dialog.duplicated(result.ids, qsTr("%n fixture(s) added", "", result.ids.length)
                                      + (result.others > 0 ? ". " + Theme.notCopied(result.others) : ""))
                }
            }
        }
    }
}
