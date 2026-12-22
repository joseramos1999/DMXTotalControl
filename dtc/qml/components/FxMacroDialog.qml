/*
  DMX Total Control
  FxMacroDialog.qml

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
 * (FX ola E) «Macro FX en un grupo»: the browser of FX macros over the
 * fixtures of a group. A click on one makes its scene and closes; the
 * programmer doesn't change. For a SHOW button and for a mapping
 */
Popup {
    id: dialog
    objectName: "fxMacroDialog"

    /** The scene made: its ID */
    signal created(int sceneId)

    /** The group of the last time: kept for the next button */
    property int groupId: -1
    property string param: ""
    /** The FX parameters of its fixtures (a macro for any parameter never
     *  goes on pan/tilt) */
    property var params: []
    /** Opened once: the browser (its tiles) is there */
    property bool used: false
    readonly property var groups: [{ id: -1, name: qsTr("All fixtures") }].concat(Core.patch.groups)

    function pickGroup(id) {
        groupId = id
        params = Core.fxMacros.openAside(id).filter(p => p.key !== "pantilt").map(p => ({
            key: p.key, label: Theme.fxParamLabel(p.key, p.name) }))
        if (!params.some(p => p.key === param))
            param = (params.find(p => p.key === "dimmer") || params[0] || { key: "" }).key
    }
    function create(macro) {
        const id = Core.fxMacros.createScene(macro.id, param, macro.name + " · " + groups.find(g => g.id === groupId).name)
        if (id < 0)
            return false
        Core.setFunctionFolder([id], qsTr("FX macros"))
        close()
        created(id)
        return true
    }

    onAboutToShow: {
        pickGroup(groups.some(g => g.id === groupId) ? groupId : -1)
        used = true
    }
    onClosed: Core.fxMacros.closeAside()
    Component.onDestruction: if (visible) Core.fxMacros.closeAside()

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(640, parent ? parent.width - 40 : 640)
    height: Math.min(640, parent ? parent.height - 40 : 640)
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    contentItem: ColumnLayout {
        spacing: 12
        Text {
            text: qsTr("FX macro on a group")
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Click a macro: it becomes a scene on those fixtures, to change later as any other")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14
            ColumnLayout {
                Layout.preferredWidth: 190
                Layout.maximumWidth: 190
                Layout.alignment: Qt.AlignTop
                spacing: 6
                Text { text: qsTr("Group"); color: Theme.textDim; font.pixelSize: Theme.fontSmall }
                ComboBox {
                    objectName: "macroGroupBox"
                    Layout.fillWidth: true
                    textRole: "name"
                    model: dialog.groups
                    currentIndex: dialog.groups.findIndex(g => g.id === dialog.groupId)
                    onActivated: (i) => dialog.pickGroup(dialog.groups[i].id)
                }
                Text { text: qsTr("Parameter"); color: Theme.textDim; font.pixelSize: Theme.fontSmall }
                ComboBox {
                    objectName: "macroParamBox"
                    Layout.fillWidth: true
                    enabled: dialog.params.length > 0
                    textRole: "label"
                    model: dialog.params
                    currentIndex: dialog.params.findIndex(p => p.key === dialog.param)
                    onActivated: (i) => dialog.param = dialog.params[i].key
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("For the macros of “Any parameter” and “On the plan”")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }
            }
            Loader {
                active: dialog.used
                Layout.fillWidth: true
                Layout.fillHeight: true
                sourceComponent: FxMacroBrowser {
                    hasSelection: true
                    picker: dialog.create
                    param: dialog.param
                    paramLabel: (dialog.params.find(p => p.key === dialog.param) || { label: "" }).label
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            AppButton { objectName: "macroCancel"; text: qsTr("Cancel"); onClicked: dialog.close() }
        }
    }
}
