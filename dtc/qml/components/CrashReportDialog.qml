/*
  DMX Total Control
  CrashReportDialog.qml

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
 * Parte 2 · 2 «Contar el fallo»: the text for a new issue on GitHub
 * (Core.crashReport), in English, shown whole: what is seen is what is
 * copied. It has no paths, no user nor computer names (scrubbed); the
 * program sends nothing: «Copiar» puts it on the clipboard, «Abrir GitHub»
 * opens the page of a new issue with nothing filled in.
 *
 * From the dialogs of the start (the session that closed), and from
 * Options › Ayuda with the sessions to choose from. A dialog of the setup
 * with a text: Esc closes it first.
 */
Popup {
    id: dialog

    /** The log of the session told */
    property string file: ""
    /** Opened from Options: the sessions before this one to choose from */
    property bool chooser: false
    property var sessions: []
    property string reportText: ""
    signal message(string text, bool isError)

    /** On the session of $log (empty: the one that closed before this one) */
    function openFor(log) {
        chooser = false
        file = log && log.length > 0 ? log : Core.crashReport.defaultSession()
        reportText = Core.crashReport.text(file)
        open()
    }
    /** With the sessions to choose from (Options) */
    function openChooser() {
        sessions = Core.crashReport.sessions()
        chooser = true
        file = Core.crashReport.defaultSession()
        reportText = file.length > 0 ? Core.crashReport.text(file) : ""
        open()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(860, parent ? parent.width - 48 : 860)
    height: Math.min(720, parent ? parent.height - 48 : 720)
    modal: true
    // (Esc closes it, before Stop all: a dialog of the setup with a text)
    focus: true
    closePolicy: Popup.CloseOnEscape
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    contentItem: ColumnLayout {
        spacing: 10
        focus: true
        Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && !Core.stopFading
        Keys.onEscapePressed: dialog.close()

        Text {
            Layout.fillWidth: true
            text: qsTr("Report the fault")
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Copy this text and paste it into a new issue on GitHub. The program sends nothing. It has no paths, nor your user name, nor the computer's name: read it before publishing it.")
            color: Theme.textDim
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            visible: dialog.chooser && dialog.sessions.length > 0
            spacing: 10
            Text { text: qsTr("Session"); color: Theme.text }
            ComboBox {
                Layout.fillWidth: true
                Layout.maximumWidth: 460
                textRole: "label"
                model: dialog.sessions
                currentIndex: Math.max(0, dialog.sessions.findIndex(s => s.file === dialog.file))
                onActivated: (i) => {
                    dialog.file = dialog.sessions[i].file
                    dialog.reportText = Core.crashReport.text(dialog.file)
                }
            }
        }
        Text {
            Layout.fillWidth: true
            visible: dialog.file.length === 0
            text: qsTr("There is no log of a session before this one yet.")
            color: Theme.textFaint
            wrapMode: Text.WordWrap
        }
        // the whole text, as it is copied
        AppScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: dialog.reportText.length > 0
            clip: true
            TextArea {
                readOnly: true
                selectByMouse: true
                text: dialog.reportText
                font.family: Theme.monoFamily
                font.pixelSize: Theme.fontSmall
                color: Theme.text
                // (shown whole: a long line goes on below, it is copied as one)
                wrapMode: TextArea.Wrap
                background: Rectangle { color: Theme.background; border.color: Theme.border; radius: Theme.radiusSmall }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            AppButton {
                text: qsTr("Open the logs folder")
                iconGlyph: Theme.iconFolderOpen
                flat: true
                onClicked: Qt.openUrlExternally(Core.localFileUrl(Core.startup.logsFolder))
            }
            Item { Layout.fillWidth: true }
            AppButton {
                text: qsTr("Open GitHub")
                iconGlyph: Theme.iconLink
                enabled: dialog.reportText.length > 0
                onClicked: Qt.openUrlExternally(Core.crashReport.issueUrl())
            }
            AppButton {
                text: qsTr("Copy")
                iconGlyph: Theme.iconCopy
                enabled: dialog.reportText.length > 0
                onClicked: {
                    Core.copyToClipboard(dialog.reportText)
                    dialog.message(qsTr("Copied: paste it into a new issue on GitHub"), false)
                }
            }
            AppButton {
                text: qsTr("Close")
                primary: true
                onClicked: dialog.close()
            }
        }
    }
}
