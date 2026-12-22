/*
  DMX Total Control
  PartChips.qml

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
import DMXTotalControl

/** The parts of a look (Programmer::partOf), to record, update or load only
 *  some of them, or those of a show, to import: a chip each; the ones there is
 *  nothing of ($offered) are off */
Flow {
    id: chips

    property var all: ["intensity", "colour", "position", "beam", "fx"]
    property var offered: all
    property var chosen: all

    spacing: 6

    /** What to give the backend: nothing when it's everything */
    readonly property var parts: offered.every(p => chosen.indexOf(p) >= 0) ? [] : all.filter(p => offered.indexOf(p) >= 0 && chosen.indexOf(p) >= 0)
    /** Is there something to do? */
    readonly property bool some: offered.some(p => chosen.indexOf(p) >= 0)

    function label(part) {
        switch (part) {
        case "intensity": return qsTr("Intensity")
        case "colour": return qsTr("Colour")
        case "position": return qsTr("Position")
        case "beam": return qsTr("Beam")
        case "patch": return qsTr("Patch")
        case "scenes": return qsTr("Scenes")
        case "palettes": return qsTr("Palettes")
        case "playbacks": return qsTr("Playback pages")
        case "surface": return qsTr("SHOW pages")
        case "mappings": return qsTr("Mappings")
        default: return qsTr("FX")
        }
    }

    Repeater {
        model: chips.all
        AppButton {
            required property string modelData
            objectName: "part_" + modelData
            text: chips.label(modelData)
            implicitHeight: 30
            enabled: chips.offered.indexOf(modelData) >= 0
            highlighted: enabled && chips.chosen.indexOf(modelData) >= 0
            onClicked: chips.chosen = highlighted ? chips.chosen.filter(p => p !== modelData) : chips.chosen.concat([modelData])
        }
    }
}
