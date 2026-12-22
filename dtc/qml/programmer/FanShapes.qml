/*
  DMX Total Control
  FanShapes.qml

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

/** How the fixtures share a fan out, in the order of the selection: of the
 *  position (XYGrid) and of any other channel (FeaturesView) */
Flow {
    id: shapes

    property string mode: "spread"
    signal picked(string mode)

    spacing: 4
    Repeater {
        model: [
            { mode: "spread", name: qsTr("Open"), tip: qsTr("From one end to the other") },
            { mode: "v", name: qsTr("V"), tip: qsTr("The ends out, the middle still") },
            { mode: "first", name: qsTr("From the first"), tip: qsTr("From the first one, more and more") }
        ]
        AppButton {
            required property var modelData
            text: modelData.name
            implicitHeight: 28
            flat: !highlighted
            highlighted: shapes.mode === modelData.mode
            onClicked: shapes.picked(modelData.mode)
            ToolTip.text: modelData.tip
            ToolTip.visible: hovered
            ToolTip.delay: 500
        }
    }
}
