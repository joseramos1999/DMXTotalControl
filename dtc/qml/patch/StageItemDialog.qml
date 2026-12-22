/*
  DMX Total Control
  StageItemDialog.qml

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

/** An item of the stage on the 2D plan (truss, LED screen, riser, text): its
 *  name, size and turn. Applied at once, saved with the show */
Popup {
    id: dialog

    property int itemId: -1
    /** The fixtures selected, to put them along it */
    property var fixtures: []
    readonly property var item: Core.stage.items.find(i => i.id === itemId) || ({ kind: "", name: "", width: 0, depth: 0, rotation: 0 })

    // (deleted, or another show opened meanwhile: nothing to change any more)
    onItemChanged: if (visible && item.kind === "") close()

    function openFor(id, selected) {
        itemId = id
        fixtures = selected
        nameField.text = item.name
        open()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(420, parent.width - 80)
    modal: true
    focus: true
    // (never with the second press of a double click on the item)
    closePolicy: Popup.CloseOnEscape
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    // metres with two decimals, kept in millimetres
    component Metres: SpinBox {
        property string key
        implicitHeight: 30
        implicitWidth: 170
        from: key === "width" ? 10 : 5
        to: 20000
        stepSize: 10
        editable: true
        value: Math.round(dialog.item[key] / 10)
        textFromValue: (v, locale) => (v / 100).toLocaleString(locale, 'f', 2) + " m"
        valueFromText: (text, locale) => Math.round(Theme.parseNumber(text, value / 100) * 100)
        validator: RegularExpressionValidator { regularExpression: /[0-9]+([.,][0-9]{0,2})?( ?m)?/ }
        onValueModified: Core.stage.change(dialog.itemId, { [key]: value * 10 })
    }

    contentItem: ColumnLayout {
        spacing: 12

        Text {
            text: dialog.item.kind === "truss" ? qsTr("Truss") : dialog.item.kind === "screen" ? qsTr("LED screen")
                : dialog.item.kind === "riser" ? qsTr("Riser") : qsTr("Text")
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
        }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 12
            rowSpacing: 10
            Text { text: qsTr("Name"); color: Theme.textDim }
            TextField {
                id: nameField
                objectName: "stageItemName"
                Layout.fillWidth: true
                color: Theme.text
                maximumLength: 64
                onEditingFinished: Core.stage.change(dialog.itemId, { name: text })
            }
            Text { visible: widthSpin.visible; text: qsTr("Length"); color: Theme.textDim }
            Metres { id: widthSpin; objectName: "stageItemWidth"; key: "width"; visible: dialog.item.kind !== "text" }
            Text { text: dialog.item.kind === "text" ? qsTr("Size of the letters") : qsTr("Depth"); color: Theme.textDim }
            Metres { objectName: "stageItemDepth"; key: "depth" }
            Text { text: qsTr("Turn"); color: Theme.textDim }
            SpinBox {
                objectName: "stageItemTurn"
                implicitHeight: 30
                implicitWidth: 170
                from: 0; to: 359; stepSize: 15; wrap: true
                editable: true
                value: Math.round(dialog.item.rotation) % 360
                textFromValue: (v, locale) => v + "°"
                valueFromText: (text, locale) => parseInt(text) || 0
                validator: RegularExpressionValidator { regularExpression: /[0-9]{1,3}°?/ }
                onValueModified: Core.stage.change(dialog.itemId, { rotation: value })
            }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            AppButton {
                objectName: "stageItemDelete"
                text: qsTr("Delete")
                iconGlyph: Theme.iconTrash
                flat: true
                onClicked: { dialog.close(); Core.stage.remove(dialog.itemId) }
            }
            AppButton {
                objectName: "stageItemSpread"
                visible: dialog.item.kind !== "text"
                enabled: dialog.fixtures.length > 0
                text: qsTr("Put the selection on it")
                iconGlyph: Theme.iconArrowsH
                ToolTip.text: qsTr("The selected fixtures along it, in the order of the selection")
                ToolTip.visible: hovered
                ToolTip.delay: 500
                onClicked: { commitEdits(); Core.stage.spread(dialog.itemId, dialog.fixtures) }
            }
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("Close"); onClicked: dialog.close() }
        }
    }
}
