/*
  DMX Total Control
  ConfirmDialog.qml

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

/** «Are you sure?» for what can't be undone:
 *  ask(question, what goes away, its button, what it does) */
Popup {
    id: dialog
    objectName: "confirmDialog"

    property string question: ""
    property string detail: ""
    property string action: ""
    property var done: null

    function ask(question, detail, action, then) {
        dialog.question = question
        dialog.detail = detail
        dialog.action = action
        done = then
        open()
    }
    function accept() {
        const then = done
        close()
        // (it may take away the item this dialog is in)
        then()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(440, parent ? parent.width - 80 : 440)
    modal: true
    focus: true
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    contentItem: ColumnLayout {
        spacing: 12
        Text {
            Layout.fillWidth: true
            text: dialog.question
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: dialog.detail
            color: Theme.textDim
            wrapMode: Text.Wrap
        }
        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("Cancel"); onClicked: dialog.close() }
            AppButton {
                objectName: "confirmAccept"
                text: dialog.action
                accentColor: Theme.danger
                primary: true
                onClicked: dialog.accept()
            }
        }
    }
}
