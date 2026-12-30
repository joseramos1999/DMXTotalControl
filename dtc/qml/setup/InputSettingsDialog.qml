/*
  DMX Total Control
  InputSettingsDialog.qml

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

/** The DMX that comes in for a universe (Core.dmxInputs): where from, its
 *  universe on the network, and how it mixes with what plays */
Popup {
    id: dialog

    property int universe: 0
    /** It has one already */
    property bool there: false
    /** [{ key, plugin, line, kind, label }]; key "": the one it has, that
     *  isn't here now */
    property var choices: []
    readonly property var source: choices[sourceBox.currentIndex] || ({ kind: "" })
    property var fixtures: []
    /** The IDs of the fixtures it rules on */
    property var chosen: []

    function openFor(universe, input, sources) {
        dialog.universe = universe
        there = !!input
        const all = Array.from(sources).map(s => ({ key: s.key, plugin: s.plugin, line: s.line, name: s.name, kind: s.kind,
                                                    label: s.plugin + " — " + s.name }))
        let index = input ? all.findIndex(s => s.plugin === input.plugin && s.name === input.name) : 0
        if (input && index < 0) {
            all.unshift({ key: "", plugin: input.plugin, line: -1, name: input.name, kind: input.kind,
                          label: qsTr("Waiting for %1").arg(input.name) })
            index = 0
        }
        choices = all
        sourceBox.currentIndex = index
        numberSpin.value = input ? input.number : universe + 1
        modeBox.currentIndex = input && input.rules ? 1 : 0
        fixtures = Core.dmxInputs.fixturesOf(universe)
        chosen = input ? Array.from(input.fixtures) : []
        open()
        if (numberRow.visible)
            Theme.edit(numberSpin)
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(500, parent.width - 80)
    modal: true
    focus: true
    // (a click outside doesn't lose what was typed)
    closePolicy: Popup.CloseOnEscape
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    contentItem: ColumnLayout {
        spacing: 12
        Keys.onReturnPressed: Theme.accept(acceptButton)
        Keys.onEnterPressed: Theme.accept(acceptButton)

        Text {
            Layout.fillWidth: true
            text: qsTr("DMX input of universe %1").arg(dialog.universe + 1)
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("What another desk or program sends goes out with what plays here. The grand master, Blackout, the parks and Stop all rule over it, and it never fires a protected special effect.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 12
            rowSpacing: 10
            Text { text: qsTr("Comes from"); color: Theme.textDim }
            ComboBox {
                id: sourceBox
                objectName: "inputSource"
                Layout.fillWidth: true
                implicitHeight: 30
                textRole: "label"
                model: dialog.choices
            }
            Text { visible: numberRow.visible; text: qsTr("Universe"); color: Theme.textDim }
            RowLayout {
                id: numberRow
                visible: dialog.source.kind === "sacn" || dialog.source.kind === "artnet"
                spacing: 10
                SpinBox {
                    id: numberSpin
                    objectName: "inputNumber"
                    implicitHeight: 30
                    implicitWidth: 130
                    from: dialog.source.kind === "sacn" ? 1 : 0
                    to: dialog.source.kind === "sacn" ? 63999 : 32767
                    editable: true
                    textFromValue: (v, locale) => String(v)
                    valueFromText: (text, locale) => parseInt(text) || 0
                }
                // the same number as the nodes of Art-Net say it
                Text {
                    visible: dialog.source.kind === "artnet"
                    text: qsTr("Net %1 · Subnet %2 · Universe %3").arg(numberSpin.value >> 8).arg((numberSpin.value >> 4) & 15).arg(numberSpin.value & 15)
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }
            Text { text: qsTr("How it mixes"); color: Theme.textDim }
            ComboBox {
                id: modeBox
                objectName: "inputMode"
                Layout.fillWidth: true
                implicitHeight: 30
                model: [qsTr("The highest wins, in the whole universe"), qsTr("It rules, on the fixtures you choose")]
            }
        }
        RowLayout {
            visible: modeBox.currentIndex === 1
            Layout.fillWidth: true
            spacing: 8
            Text {
                Layout.fillWidth: true
                text: dialog.fixtures.length > 0 ? qsTr("Fixtures: %1 of %2").arg(dialog.chosen.length).arg(dialog.fixtures.length)
                                                 : qsTr("There are no fixtures in this universe")
                color: Theme.textDim
                elide: Text.ElideRight
            }
            AppButton { objectName: "inputAll"; text: qsTr("All"); flat: true; implicitHeight: 26; onClicked: dialog.chosen = Array.from(dialog.fixtures).map(f => f.id) }
            AppButton { text: qsTr("None"); flat: true; implicitHeight: 26; onClicked: dialog.chosen = [] }
        }
        ListView {
            objectName: "inputFixtures"
            visible: modeBox.currentIndex === 1 && count > 0
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 200)
            clip: true
            model: dialog.fixtures
            ScrollBar.vertical: AppScrollBar {}
            delegate: CheckBox {
                required property var modelData
                width: ListView.view.width - 12
                height: 28
                text: modelData.address + "  " + modelData.name
                checked: dialog.chosen.indexOf(modelData.id) >= 0
                onToggled: {
                    const id = modelData.id
                    dialog.chosen = checked ? dialog.chosen.concat([id]) : dialog.chosen.filter(c => c !== id)
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            AppButton {
                objectName: "inputRemove"
                visible: dialog.there
                text: qsTr("Remove")
                accentColor: Theme.danger
                onClicked: {
                    Core.dmxInputs.clearInput(dialog.universe)
                    dialog.close()
                }
            }
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("Cancel"); onClicked: dialog.close() }
            AppButton {
                id: acceptButton
                objectName: "inputSave"
                text: qsTr("Save")
                primary: true
                enabled: sourceBox.currentIndex >= 0 && (modeBox.currentIndex === 0 || dialog.chosen.length > 0)
                onClicked: {
                    commitEdits()
                    if (Core.dmxInputs.setInput(dialog.universe, { plugin: dialog.source.plugin, line: dialog.source.line, number: numberSpin.value,
                                                                   rules: modeBox.currentIndex === 1, fixtures: dialog.chosen }))
                        dialog.close()
                }
            }
        }
    }
}
