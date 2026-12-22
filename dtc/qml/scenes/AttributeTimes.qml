/*
  DMX Total Control
  AttributeTimes.qml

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

/**
 * The times of each attribute of a static or FX scene (its delay, its
 * fades and the curve of its fade in), over the ones of the scene and the
 * crossfade of its group: "=" is the scene's
 */
GridLayout {
    id: times

    /** Core.effects.info of the scene */
    property var info: ({})
    readonly property var parts: info.attributeTimes || []

    // (Cuelist::timeGroupToString, Cuelist::curveToString)
    readonly property var names: ({ intensity: qsTr("Intensity"), colour: qsTr("Colour"),
                                    position: qsTr("Position"), beam: qsTr("Beam") })
    readonly property var curves: [
        { key: "", name: "=" },
        { key: "linear", name: qsTr("Linear") },
        { key: "smooth", name: qsTr("Smooth") },
        { key: "slowstart", name: qsTr("Slow start") },
        { key: "faststart", name: qsTr("Fast start") }
    ]

    columns: 5
    columnSpacing: 12
    rowSpacing: 4

    component Header: Text {
        color: Theme.textFaint
        font.weight: Font.Bold
        font.pixelSize: Theme.fontSmall
    }

    Header { text: qsTr("Attribute") }
    Header { text: qsTr("Delay") }
    Header { text: qsTr("Fade in") }
    Header { text: qsTr("Fade out") }
    Header { text: qsTr("Curve") }

    Repeater {
        // (by index: a time that changes keeps the field being edited)
        model: times.parts.length * 5
        delegate: Loader {
            id: cell
            required property int index
            readonly property var part: times.parts[Math.floor(index / 5)] || ({})
            readonly property string key: ["", "delay", "fadeIn", "fadeOut", "curve"][index % 5]
            sourceComponent: key === "" ? nameCell : key === "curve" ? curveCell : timeCell

            Component {
                id: nameCell
                Text {
                    text: times.names[cell.part.attribute] || ""
                    color: cell.part.delay >= 0 || cell.part.fadeIn >= 0 || cell.part.fadeOut >= 0 || cell.part.curve
                           ? Theme.text : Theme.textDim
                }
            }
            Component {
                id: timeCell
                CueTimeField {
                    objectName: "time-" + cell.part.attribute + "-" + cell.key
                    readonly property int value: cell.part[cell.key] ?? -1
                    implicitWidth: 72
                    implicitHeight: 26
                    allowSame: true
                    same: value < 0
                    ms: Math.max(0, value)
                    sameBase: times.info[cell.key] || 0
                    // (typed for the scene shown before and not entered: let go)
                    readonly property int scene: times.info.id ?? -1
                    onSceneChanged: { typed = false; text = Qt.binding(() => shown) }
                    // (-2 is "=")
                    onCommitted: (v) => Core.effects.setAttributeTime(times.info.id, cell.part.attribute, cell.key, Math.max(-1, v))
                }
            }
            Component {
                id: curveCell
                ComboBox {
                    implicitWidth: 150
                    implicitHeight: 26
                    model: times.curves
                    textRole: "name"
                    currentIndex: Math.max(0, times.curves.findIndex(c => c.key === (cell.part.curve || "")))
                    onActivated: (i) => Core.effects.setAttributeTime(times.info.id, cell.part.attribute, "curve", times.curves[i].key)
                }
            }
        }
    }
}
