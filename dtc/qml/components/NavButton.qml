/*
  DMX Total Control
  NavButton.qml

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

AbstractButton {
    id: control

    property string iconGlyph: ""
    property string shortcutHint: ""
    /** (barra de pestañas · ola 1) A page off the rail, shown at its end while
     *  it is on screen: dimmed */
    property bool dimmed: false
    /** Its screen is locked: a padlock (it asks the password) */
    property bool locked: false

    /** A long press (a finger, or the mouse held): the menu of the rail,
     *  never the page (no click after it) */
    signal contextRequested()
    onPressAndHold: contextRequested()

    width: 76
    height: 66
    checkable: true
    hoverEnabled: true
    focusPolicy: Qt.NoFocus

    // (its keys; its whole name when it is shortened)
    ToolTip.visible: hovered && (shortcutHint.length > 0 || nameText.truncated)
    ToolTip.delay: 600
    ToolTip.text: (nameText.truncated ? control.text + (shortcutHint.length > 0 ? "  ·  " : "") : "") + shortcutHint
    opacity: dimmed ? 0.55 : 1

    background: Rectangle {
        color: control.checked ? Theme.surfaceRaised : (control.hovered ? Theme.surface : "transparent")
        radius: Theme.radius

        Rectangle {
            visible: control.checked
            width: 3
            height: parent.height - 20
            radius: 2
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            color: Theme.accent
        }
    }

    contentItem: Column {
        spacing: 5
        topPadding: 11

        IconLabel {
            anchors.horizontalCenter: parent.horizontalCenter
            icon: control.iconGlyph
            size: 18
            color: control.checked ? Theme.accent : Theme.textDim
        }
        Text {
            id: nameText
            anchors.horizontalCenter: parent.horizontalCenter
            // (a name wider than the button takes the rail as before, 84 px:
            // «Programmieren», «Mapeamentos» whole; only a longer one is
            // shortened, whole in the tooltip)
            width: Math.min(implicitWidth, control.width + 8)
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            text: control.text
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSmall
            font.weight: Font.DemiBold
            color: control.checked ? Theme.text : Theme.textDim
        }
    }

    // locked: it asks the password
    IconLabel {
        visible: control.locked
        anchors { right: parent.right; top: parent.top; margins: 6 }
        icon: Theme.iconLock
        size: 10
        color: Theme.warning
    }
}
