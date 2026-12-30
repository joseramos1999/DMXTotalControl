/*
  DMX Total Control
  OutputSettingsDialog.qml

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

/** Where a network output goes (Art-Net, sACN): the universe it has on the
 *  network, to everybody or to one address, and its priority in sACN */
Popup {
    id: dialog

    property int universe: 0
    property int output: 0
    /** "artnet" or "sacn" */
    property string kind: "artnet"
    property string name: ""
    /** The Art-Net nodes that answer: [{ name, address }] */
    property var nodes: []

    function openFor(universe, output) {
        const out = Core.io.universes[universe].outputs[output]
        dialog.universe = universe
        dialog.output = output
        kind = out.kind
        name = out.plugin + " — " + out.outputName
        nodes = []
        numberSpin.value = out.settings.universe
        sendTo.currentIndex = out.settings.address.length > 0 ? 1 : 0
        addressField.text = out.settings.address
        prioritySpin.value = kind === "sacn" ? out.settings.priority : 100
        blindSwitch.checked = out.blindPreview
        open()
        Theme.edit(numberSpin)
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(460, parent.width - 80)
    modal: true
    focus: true
    // (a click outside doesn't lose what was typed)
    closePolicy: Popup.CloseOnEscape
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    Timer {
        interval: 2000
        repeat: true
        triggeredOnStart: true
        running: dialog.visible && dialog.kind === "artnet"
        onTriggered: dialog.nodes = Core.io.networkNodes(dialog.universe, dialog.output)
    }

    contentItem: ColumnLayout {
        spacing: 12
        Keys.onReturnPressed: Theme.accept(acceptButton)
        Keys.onEnterPressed: Theme.accept(acceptButton)

        Text {
            Layout.fillWidth: true
            text: dialog.name
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
            elide: Text.ElideRight
        }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 12
            rowSpacing: 10
            Text { text: qsTr("Universe"); color: Theme.textDim }
            RowLayout {
                spacing: 10
                SpinBox {
                    id: numberSpin
                    objectName: "outputNumber"
                    implicitHeight: 30
                    implicitWidth: 130
                    from: dialog.kind === "sacn" ? 1 : 0
                    to: dialog.kind === "sacn" ? 63999 : 32767
                    editable: true
                    textFromValue: (v, locale) => String(v)
                    valueFromText: (text, locale) => parseInt(text) || 0
                }
                // the same number as the nodes of Art-Net say it
                Text {
                    visible: dialog.kind === "artnet"
                    text: qsTr("Net %1 · Subnet %2 · Universe %3").arg(numberSpin.value >> 8).arg((numberSpin.value >> 4) & 15).arg(numberSpin.value & 15)
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }
            Text { text: qsTr("Send to"); color: Theme.textDim }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                ComboBox {
                    id: sendTo
                    objectName: "outputSendTo"
                    implicitHeight: 30
                    model: [qsTr("Everybody"), qsTr("One address")]
                }
                TextField {
                    id: addressField
                    objectName: "outputAddress"
                    Layout.fillWidth: true
                    implicitHeight: 30
                    visible: sendTo.currentIndex === 1
                    placeholderText: "192.168.1.50"
                    color: acceptableInput ? Theme.text : Theme.readable(Theme.danger, Theme.surface)
                    validator: RegularExpressionValidator {
                        // (no 08 nor 010: they would be read as octal)
                        regularExpression: /((25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9]?[0-9])\.){3}(25[0-5]|2[0-4][0-9]|1[0-9][0-9]|[1-9]?[0-9])/
                    }
                }
            }
            Text { visible: dialog.kind === "sacn"; text: qsTr("Priority"); color: Theme.textDim }
            RowLayout {
                visible: dialog.kind === "sacn"
                spacing: 10
                SpinBox {
                    id: prioritySpin
                    objectName: "outputPriority"
                    implicitHeight: 30
                    implicitWidth: 130
                    from: 0; to: 200
                    editable: true
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("With several senders, the highest wins (usual: 100)")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text { text: qsTr("With Blind, send what you program"); color: Theme.text }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("For a visualizer, not for real lights. What you program of the protected special effects isn't sent")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }
            }
            AppSwitch { id: blindSwitch; objectName: "outputBlind" }
        }
        // the nodes: a click sends only to that one
        Text {
            visible: dialog.kind === "artnet"
            text: dialog.nodes.length > 0 ? qsTr("Art-Net nodes that answer") : qsTr("No Art-Net node has answered yet")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
        ListView {
            objectName: "outputNodes"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 140)
            visible: count > 0
            clip: true
            model: dialog.nodes
            ScrollBar.vertical: AppScrollBar {}
            delegate: ItemDelegate {
                id: node
                required property var modelData
                width: ListView.view.width
                height: 28
                contentItem: Text {
                    text: node.modelData.name + " — " + node.modelData.address
                    textFormat: Text.PlainText
                    color: Theme.text
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle { radius: 4; color: node.hovered ? Theme.surfaceHover : "transparent" }
                onClicked: {
                    sendTo.currentIndex = 1
                    addressField.text = modelData.address
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("Cancel"); onClicked: dialog.close() }
            AppButton {
                id: acceptButton
                objectName: "outputSave"
                text: qsTr("Save")
                primary: true
                enabled: sendTo.currentIndex === 0 || addressField.acceptableInput
                onClicked: {
                    commitEdits()
                    if (Core.io.setOutputSettings(dialog.universe, dialog.output,
                                                  { universe: numberSpin.value, address: sendTo.currentIndex === 0 ? "" : addressField.text,
                                                    priority: prioritySpin.value, blindPreview: blindSwitch.checked }))
                        dialog.close()
                }
            }
        }
    }
}
