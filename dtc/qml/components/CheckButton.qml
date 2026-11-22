/*
  DMX Total Control
  CheckButton.qml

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
import DMXTotalControl.Backend

/**
 * «Revisar» (Parte 2 · 6): the button of the check of the setup, in the
 * header of Patch, Outputs and Mappings. It opens (and closes) the panel
 * «Revisión del montaje» (Main.qml: the pages pass on its clicked()). On
 * it, how the show is on this computer: a red disc with the number of grave
 * problems, else an amber one with the warnings, else a small green tick
 * (the information never counts). Never disabled: the check only reads.
 */
AppButton {
    id: button

    /** The panel is open: the button is lit */
    property bool panelOpen: Core.check.panelOpen
    /** A narrow header: the glyph and the disc, without the text */
    property bool compact: false

    readonly property int grave: Core.check.graveCount
    readonly property int warnings: Core.check.warningCount
    readonly property int infos: Core.check.infoCount
    /** The colour of the disc ("transparent": the green tick) */
    readonly property color badgeColor: grave > 0 ? Theme.danger : warnings > 0 ? Theme.warning : "transparent"
    readonly property int badgeCount: grave > 0 ? grave : warnings

    text: compact ? "" : qsTr("Check")
    iconGlyph: Theme.iconClipboardCheck
    highlighted: panelOpen
    // (room for the disc on the right)
    rightPadding: (compact ? 8 : 12) + badge.width + 6

    ToolTip.text: qsTr("Check the rig: %1, %2, %3")
                  .arg(qsTr("%n grave", "", grave))
                  .arg(qsTr("%n warning(s)", "", warnings))
                  .arg(qsTr("%n information", "", infos))
    ToolTip.visible: hovered
    ToolTip.delay: 500

    // the count, or the tick
    Rectangle {
        id: badge
        anchors { right: parent.right; rightMargin: button.compact ? 6 : 9; verticalCenter: parent.verticalCenter }
        readonly property bool tick: button.badgeColor.a === 0
        width: tick ? 16 : Math.max(18, countText.implicitWidth + 10)
        height: tick ? 16 : 18
        radius: height / 2
        color: tick ? Qt.alpha(Theme.success, 0.18) : Theme.fill(button.badgeColor)
        border.color: tick ? Qt.alpha(Theme.success, 0.6) : "transparent"
        Text {
            id: countText
            visible: !badge.tick
            anchors.centerIn: parent
            text: button.badgeCount > 99 ? "99+" : String(button.badgeCount)
            color: Theme.textOn(badge.color)
            font.pixelSize: 11
            font.weight: Font.Bold
        }
        IconLabel {
            visible: badge.tick
            anchors.centerIn: parent
            icon: Theme.iconCheck
            size: 9
            color: Theme.readable(Theme.success)
        }
    }
}
