/*
  DMX Total Control
  PatchSheetDialog.qml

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
import QtQuick.Dialogs
import DMXTotalControl
import DMXTotalControl.Backend
import "../programmer/fxbrowser.js" as Browser

/** The patch sheet: which fixtures, as a PDF to print, a CSV or the MVR of a visualizer */
Popup {
    id: dialog

    signal message(string text, bool isError)

    /** What can go on the sheet: [{name, ids}], empty ones left out */
    property var scopes: []
    readonly property var scope: scopes[Math.max(0, scopeCombo.currentIndex)] || { name: "", ids: [] }
    property string format: "pdf"

    /** Open it; $selected: the fixtures selected now, offered too */
    function ask(selected) {
        const list = [{ name: "", label: qsTr("All the fixtures"), ids: Core.patch.fixtures.map(f => f.id) },
                      { name: qsTr("Selection"), ids: selected }]
        const universes = [...new Set(Core.patch.fixtures.map(f => f.universe))].sort((a, b) => a - b)
        for (const u of universes)
            list.push({ name: qsTr("Universe %1").arg(u + 1), ids: Core.patch.fixtures.filter(f => f.universe === u).map(f => f.id) })
        for (const t of Core.patch.fixtureTypes)
            list.push({ name: t.model.length ? (t.manufacturer + " " + t.model).trim() : Theme.kindName(t.kind), ids: t.ids })
        for (const g of Core.patch.groups)
            list.push({ name: qsTr("Group %1").arg(g.name), ids: g.fixtures })
        scopes = list.filter(s => s.ids.length > 0)
        scopeCombo.currentIndex = 0
        open()
    }
    function start(kind) {
        format = kind
        // (an MVR with the name of the show beside it is its project of the 3D
        // visualizer: VisualizerLink)
        const what = scope.name.length ? scope.name : kind === "mvr" ? "patch" : ""
        const name = Browser.fileName(Core.showTitle + (what.length ? " - " + what : ""), "Patch")
        fileDialog.selectedFile = String(Core.dialogFolder("patchsheet")).replace(/\/$/, "") + "/"
                                  + encodeURIComponent(name) + "." + kind
        fileDialog.start()
    }
    function save(url) {
        const error = Core.patch.exportSheet(url, scope.ids, Core.showTitle + (scope.name.length ? " · " + scope.name : ""),
                                             labelsBox.checked)
        dialog.message(error.length ? error : qsTr("Patch sheet saved"), error.length > 0)
        if (!error.length)
            dialog.close()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 420
    modal: true
    padding: 18

    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    contentItem: ColumnLayout {
        spacing: 12

        Text {
            text: qsTr("Patch sheet")
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("The number, name, mode, address, groups and DIP switches of each fixture. The PDF also has the 2D plan with its legend.")
                  + "\n\n" + qsTr("The MVR is the rig for a visualizer: each fixture with its type, its address and its place on the plan.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
        ComboBox {
            id: scopeCombo
            objectName: "sheetScope"
            Layout.fillWidth: true
            model: dialog.scopes.map(s => (s.label || s.name) + " (" + s.ids.length + ")")
        }
        CheckBox {
            id: labelsBox
            objectName: "sheetLabels"
            text: qsTr("In the PDF, a label to stick on each fixture")
        }
        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("Cancel"); onClicked: dialog.close() }
            AppButton { text: "MVR…"; enabled: dialog.scope.ids.length > 0; onClicked: dialog.start("mvr") }
            AppButton { text: "CSV…"; enabled: dialog.scope.ids.length > 0; onClicked: dialog.start("csv") }
            AppButton { text: "PDF…"; primary: true; enabled: dialog.scope.ids.length > 0; onClicked: dialog.start("pdf") }
        }
    }

    AppFileDialog {
        id: fileDialog
        kind: "patchsheet"
        fileMode: FileDialog.SaveFile
        title: qsTr("Patch sheet")
        defaultSuffix: dialog.format
        nameFilters: [dialog.format.toUpperCase() + " (*." + dialog.format + ")"]
        onAccepted: dialog.save(selectedFile)
    }
}
