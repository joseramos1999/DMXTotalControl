/*
  DMX Total Control
  FixtureTile.qml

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
import DMXTotalControl

Rectangle {
    id: tile

    property string name: ""
    /** Its model (maker and model): the tooltip says it */
    property string type: ""
    property string address: ""
    /** Its number, for the command line (0: none) */
    property int number: 0
    /** Its kind (Theme.kindIcon) and the colour of its type, as on the plan */
    property string kind: ""
    property int colorIndex: -1
    property bool selected: false
    /** Its place in the selection (1: the first; 0: not in it), as the plan
     *  numbers it: the order of the FX and the fans */
    property int order: 0

    /** The keys held (Qt.ControlModifier, Qt.ShiftModifier, Qt.AltModifier):
     *  the page builds the selection with them */
    signal clicked(int modifiers)

    radius: Theme.radiusSmall
    color: selected ? Qt.alpha(Theme.accent, 0.22) : (mouse.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised)
    border.color: selected ? Theme.accent : Theme.border
    border.width: selected ? 2 : 1

    // its place in the selection, before the name
    Rectangle {
        id: orderPill
        anchors { left: parent.left; top: parent.top; leftMargin: 6; topMargin: 7 }
        visible: tile.order > 0
        width: Math.max(height, orderText.implicitWidth + 8)
        height: 16
        radius: height / 2
        color: Theme.accentFill
        Text {
            id: orderText
            anchors.centerIn: parent
            text: tile.order
            font.family: Theme.monoFamily
            font.pixelSize: 10
            font.weight: Font.Bold
            color: Theme.accentText
        }
    }
    Text {
        id: numberText
        anchors { right: parent.right; top: parent.top; margins: 7 }
        visible: tile.number > 0
        text: tile.number
        font.family: Theme.monoFamily
        font.pixelSize: 10
        font.weight: Font.Bold
        color: tile.selected ? Theme.text : Theme.textFaint
    }
    Text {
        anchors { left: orderPill.visible ? orderPill.right : parent.left
                  right: numberText.visible ? numberText.left : parent.right
                  top: parent.top; margins: 8; leftMargin: orderPill.visible ? 5 : 8 }
        text: tile.name
        elide: Text.ElideRight
        font.pixelSize: Theme.fontSmall + 1
        font.weight: Font.DemiBold
        color: Theme.text
    }
    Text {
        anchors { left: parent.left; bottom: parent.bottom; margins: 8 }
        text: tile.address
        font.family: Theme.monoFamily
        font.pixelSize: 10
        color: Theme.textDim
    }
    // its kind, in the colour of its type (the plan's glyph); the tooltip
    // names the model
    IconLabel {
        anchors { right: parent.right; bottom: parent.bottom; margins: 8 }
        visible: tile.kind.length > 0
        icon: Theme.kindIcon(tile.kind)
        size: 11
        color: Theme.fixtureTypeColor(tile.colorIndex)
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: (ev) => tile.clicked(ev.modifiers)
        ToolTip.text: tile.kind.length > 0 ? Theme.kindName(tile.kind) + (tile.type.length > 0 ? " · " + tile.type : "")
                                           : tile.type
        ToolTip.visible: containsMouse && ToolTip.text.length > 0
        ToolTip.delay: 600
    }
}
