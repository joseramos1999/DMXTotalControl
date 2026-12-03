/*
  DMX Total Control
  PlanPickTools.qml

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

/**
 * «Recuadro», «Lazo» and «Trazo»: what a drag on the empty stage of a
 * StagePlan draws (its pickTool), on the plans of «Programar» and of the
 * Patch. Only their icons when $compact (the tooltips name them)
 */
Row {
    id: tools

    /** "band", "lasso" or "stroke" */
    property string tool: "band"
    property bool compact: false
    signal picked(string tool)

    spacing: 0

    Repeater {
        model: [
            { key: "band", text: qsTr("Box"), glyph: Theme.iconBand,
              tip: qsTr("Draw a box over the fixtures: they are numbered the way you draw it (to the left: from the right; up: the front row first)") },
            { key: "lasso", text: qsTr("Lasso"), glyph: Theme.iconLasso,
              tip: qsTr("Draw around the fixtures: they are numbered as the plan reads, the back row first, each one left to right") },
            { key: "stroke", text: qsTr("Stroke"), glyph: Theme.iconStroke,
              tip: qsTr("Draw across the fixtures: they are numbered in the order you touch them") }
        ]
        AppButton {
            required property var modelData
            text: tools.compact ? "" : modelData.text
            iconGlyph: modelData.glyph
            implicitHeight: 28
            highlighted: tools.tool === modelData.key
            Accessible.name: modelData.text
            ToolTip.text: Theme.labelled(tools.compact ? modelData.text : "", modelData.tip)
            ToolTip.visible: hovered
            ToolTip.delay: 500
            onClicked: tools.picked(modelData.key)
        }
    }
}
