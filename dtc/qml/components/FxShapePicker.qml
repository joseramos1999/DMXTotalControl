/*
  DMX Total Control
  FxShapePicker.qml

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
import "fxshapes.js" as Shapes

/**
 * The figures of pan/tilt, to pick one; or the shape of any other FX by
 * three named axes (shape, side of the base, direction: fxshapes.js).
 * The mode number is still what is saved, and the help shows it
 */
Popup {
    id: picker

    property bool figure: false
    property int current: 1
    /** The fixtures don't all have the shape shown (or there is no FX yet):
     *  nothing is chosen, and the first click sends even the shape shown */
    property bool mixed: false
    /** The axes of the current mode */
    readonly property var axes: Shapes.axesOf(current) || ({ shape: "sine", side: "around", reversed: false })

    signal picked(int value)

    function openFor(isFigure, value, isMixed) {
        figure = isFigure
        current = value
        mixed = !!isMixed
        open()
    }
    /** A mode on the axes: it plays at once, the picker stays open */
    function choose(mode) {
        if (mode <= 0 || (mode === current && !mixed))
            return
        mixed = false
        current = mode
        picked(mode)
    }

    function shapeName(key) {
        switch (key) {
        case "sine": return qsTr("Sine")
        case "bump": return qsTr("Bump")
        case "triangle": return qsTr("Triangle")
        case "sawUp": return qsTr("Saw up")
        case "square": return qsTr("Square")
        case "pulse": return qsTr("Pulse")
        case "invertedSquare": return qsTr("Inverted square")
        case "sawDown": return qsTr("Saw down")
        }
        return ""
    }
    function sideName(key) {
        switch (key) {
        case "around": return qsTr("Around")
        case "above": return qsTr("Above")
        case "below": return qsTr("Below")
        }
        return ""
    }
    function directionName(reversed) {
        return reversed ? qsTr("Last to first") : qsTr("First to last")
    }
    /** A mode in words, with its number */
    function describe(mode) {
        const a = Shapes.axesOf(mode)
        if (a === null)
            return ""
        return qsTr("%1 · %2 · %3 · mode %4").arg(shapeName(a.shape)).arg(sideName(a.side)).arg(directionName(a.reversed)).arg(mode)
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: figure ? 560 : 660
    modal: true
    padding: 16
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    component Caption: Text {
        color: Theme.textDim
        font.pixelSize: Theme.fontSmall
        font.weight: Font.DemiBold
        elide: Text.ElideRight
    }

    contentItem: ColumnLayout {
        spacing: 10

        Text {
            text: picker.figure ? qsTr("Figure") : qsTr("Shape")
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
        }
        Text {
            Layout.fillWidth: true
            visible: !picker.figure
            wrapMode: Text.WordWrap
            text: qsTr("The dotted line is the base value. Choose the shape, the side of the base it goes on and the way it travels over the fixtures; the show keeps its mode number.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }

        // ------------------------------------------------------------ figures
        GridLayout {
            Layout.fillWidth: true
            visible: picker.figure
            columns: 4
            columnSpacing: 6
            rowSpacing: 6

            Repeater {
                model: picker.figure ? Theme.fxFigureNames.length : 0
                delegate: Rectangle {
                    id: cell
                    required property int index
                    readonly property bool selected: index === picker.current
                    objectName: "figure_" + index
                    Layout.fillWidth: true
                    implicitHeight: 96
                    radius: Theme.radiusSmall
                    color: selected ? Qt.alpha(Theme.accent, 0.25) : (cellMouse.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised)
                    border.color: selected ? Theme.accent : Theme.border

                    FxShape {
                        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: label.top; margins: 6 }
                        figure: true
                        value: cell.index
                        color: cell.selected ? Theme.accent : Theme.text
                    }
                    Text {
                        id: label
                        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 4 }
                        horizontalAlignment: Text.AlignHCenter
                        text: Theme.fxFigureNames[cell.index]
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                    MouseArea {
                        id: cellMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: { picker.picked(cell.index); picker.close() }
                    }
                }
            }
        }

        // ------------------------------------------------------------ shape
        // each drawn on the side and in the direction chosen, when it has them
        GridLayout {
            Layout.fillWidth: true
            visible: !picker.figure
            columns: 4
            columnSpacing: 6
            rowSpacing: 6

            Repeater {
                model: picker.figure ? [] : Shapes.shapeKeys()
                delegate: Rectangle {
                    id: shapeCell
                    required property string modelData
                    readonly property bool selected: !picker.mixed && modelData === picker.axes.shape
                    readonly property int mode: Shapes.pick(modelData, picker.axes.side, picker.axes.reversed)
                    objectName: "shape_" + modelData
                    Layout.fillWidth: true
                    implicitHeight: 70
                    radius: Theme.radiusSmall
                    color: selected ? Qt.alpha(Theme.accent, 0.25) : (shapeMouse.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised)
                    border.color: selected ? Theme.accent : Theme.border

                    FxShape {
                        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: shapeLabel.top; margins: 6 }
                        value: shapeCell.mode
                        color: shapeCell.selected ? Theme.accent : Theme.text
                    }
                    Text {
                        id: shapeLabel
                        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 4; leftMargin: 4; rightMargin: 4 }
                        horizontalAlignment: Text.AlignHCenter
                        text: picker.shapeName(shapeCell.modelData)
                        color: shapeCell.selected ? Theme.text : Theme.textDim
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                    MouseArea {
                        id: shapeMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: picker.choose(shapeCell.mode)
                    }
                    // (its name in full, with the mode a click sends)
                    ToolTip {
                        objectName: "shapeTip_" + shapeCell.modelData
                        visible: shapeMouse.containsMouse
                        text: picker.describe(shapeCell.mode)
                    }
                }
            }
        }

        // the sides and the directions the shape has; the others off
        GridLayout {
            Layout.fillWidth: true
            visible: !picker.figure
            columns: 2
            columnSpacing: 10
            rowSpacing: 6

            Caption { Layout.preferredWidth: 80; text: qsTr("Side") }
            Flow {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: picker.figure ? [] : Shapes.sides
                    // (on an item: a button off gets no hover, and its tip says why)
                    delegate: Item {
                        id: sideItem
                        required property string modelData
                        readonly property bool can: Shapes.sidesOf(picker.axes.shape).indexOf(modelData) >= 0
                        implicitWidth: sideButton.implicitWidth
                        implicitHeight: sideButton.implicitHeight
                        width: implicitWidth
                        height: implicitHeight
                        AppButton {
                            id: sideButton
                            objectName: "side_" + sideItem.modelData
                            anchors.fill: parent
                            implicitHeight: 28
                            text: picker.sideName(sideItem.modelData)
                            enabled: sideItem.can
                            highlighted: !picker.mixed && sideItem.modelData === picker.axes.side
                            onClicked: picker.choose(Shapes.pick(picker.axes.shape, sideItem.modelData, picker.axes.reversed))
                        }
                        HoverHandler { id: sideHover }
                        ToolTip {
                            objectName: "sideTip_" + sideItem.modelData
                            visible: sideHover.hovered
                            text: sideItem.can ? picker.sideName(sideItem.modelData) : qsTr("Off: this shape doesn't go on that side of the base")
                        }
                    }
                }
            }
            Caption { Layout.preferredWidth: 80; text: qsTr("Direction") }
            Flow {
                Layout.fillWidth: true
                spacing: 6
                Repeater {
                    model: picker.figure ? [] : [false, true]
                    delegate: Item {
                        id: directionItem
                        required property bool modelData
                        readonly property bool can: !modelData || Shapes.canReverse(picker.axes.shape, picker.axes.side)
                        implicitWidth: directionButton.implicitWidth
                        implicitHeight: directionButton.implicitHeight
                        width: implicitWidth
                        height: implicitHeight
                        AppButton {
                            id: directionButton
                            objectName: directionItem.modelData ? "direction_back" : "direction_forward"
                            anchors.fill: parent
                            implicitHeight: 28
                            text: (directionItem.modelData ? "← " : "→ ") + picker.directionName(directionItem.modelData)
                            enabled: directionItem.can
                            highlighted: !picker.mixed && directionItem.modelData === picker.axes.reversed
                            onClicked: picker.choose(Shapes.modeOf(picker.axes.shape, picker.axes.side, directionItem.modelData))
                        }
                        HoverHandler { id: directionHover }
                        ToolTip {
                            objectName: directionItem.modelData ? "directionTip_back" : "directionTip_forward"
                            visible: directionHover.hovered
                            text: directionItem.can ? picker.directionName(directionItem.modelData)
                                                    : qsTr("Off: this shape only goes from the first fixture to the last")
                        }
                    }
                }
            }
        }
        // what it is, with the number the show keeps (none chosen: nothing,
        // its line kept: the picker doesn't move under the hand at a click)
        Text {
            objectName: "shapeMode"
            Layout.fillWidth: true
            visible: !picker.figure
            opacity: picker.mixed ? 0 : 1
            text: picker.describe(picker.current)
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }
    }
}
