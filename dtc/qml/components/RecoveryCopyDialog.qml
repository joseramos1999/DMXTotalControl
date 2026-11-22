/*
  DMX Total Control
  RecoveryCopyDialog.qml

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
 * Parte 2 · 2: a recovery copy kept aside (Open ▾ › «Copias de
 * recuperación»): the unsaved changes of a show that an answer after a crash
 * didn't use. It opens as an untitled show (Save as asks where: nothing writes
 * over its show by mistake); «Descartar la copia» deletes it, the only way it
 * goes before the next Save of its show or 30 days.
 */
Popup {
    id: dialog

    /** The copy: { file, show, title, time, asideAt } (Core.startup.asideCopies) */
    property var copy: ({})
    /** Open it (Main asks for the unsaved changes of the show open first) */
    signal openWanted(string file)
    signal message(string text, bool isError)

    function ask(entry) {
        copy = entry
        open()
    }
    function when(d) {
        return d && !isNaN(d.getTime()) ? d.toLocaleString(Qt.locale(), Locale.ShortFormat) : "—"
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(500, parent ? parent.width - 48 : 500)
    modal: true
    closePolicy: Popup.NoAutoClose
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    contentItem: ColumnLayout {
        spacing: 12
        Text {
            Layout.fillWidth: true
            text: qsTr("Recovery copy of “%1”").arg(dialog.copy.title || "")
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("The changes that weren't saved, as they were at %1. It opens as an untitled show: save it with Save as. It stays here until its show is saved again, or 30 days.")
                  .arg(dialog.when(dialog.copy.time))
            color: Theme.textDim
            wrapMode: Text.WordWrap
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Discarding it deletes it for good.")
            color: Theme.textFaint
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            AppButton {
                text: qsTr("Discard the copy")
                iconGlyph: Theme.iconTrash
                flat: true
                accentColor: Theme.danger
                onClicked: {
                    const file = dialog.copy.file
                    dialog.close()
                    if (Core.startup.discardAsideCopy(file))
                        dialog.message(qsTr("Recovery copy deleted"), false)
                }
            }
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("Cancel"); onClicked: dialog.close() }
            AppButton {
                text: qsTr("Open")
                primary: true
                onClicked: {
                    dialog.close()
                    dialog.openWanted(dialog.copy.file)
                }
            }
        }
    }
}
