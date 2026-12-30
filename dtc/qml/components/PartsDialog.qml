/*
  DMX Total Control
  PartsDialog.qml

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

/** Which parts of a look to update or to load, or of a show to import: ask() */
Popup {
    id: dialog

    property string title: ""
    property string note: ""
    property string action: ""
    property var done: null
    /** The parts there can be, in their order */
    property alias all: chips.all

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 420
    modal: true
    focus: true
    // (a click outside doesn't lose what was typed)
    closePolicy: Popup.CloseOnEscape
    padding: 18

    /** Ask for the parts among $offered: $then([parts]), the ones chosen */
    function ask(heading, text, button, offered, then) {
        title = heading
        note = text
        action = button
        done = then
        chips.offered = offered
        // (one alone needs no choice; several: the user says which)
        chips.chosen = offered.length === 1 ? offered : []
        open()
    }
    function accept() {
        const chosen = chips.all.filter(p => chips.offered.indexOf(p) >= 0 && chips.chosen.indexOf(p) >= 0)
        if (chosen.length === 0)
            return
        close()
        done(chosen)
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
            Layout.fillWidth: true
            text: dialog.title
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
            wrapMode: Text.WordWrap
        }
        PartChips { id: chips; Layout.fillWidth: true }
        Text {
            Layout.fillWidth: true
            text: dialog.note
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("Cancel"); onClicked: dialog.close() }
            AppButton {
                id: acceptButton
                objectName: "partsAccept"
                text: dialog.action
                primary: true
                enabled: chips.some
                onClicked: dialog.accept()
            }
        }
    }
}
