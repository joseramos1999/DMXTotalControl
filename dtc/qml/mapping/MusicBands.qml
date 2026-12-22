/*
  DMX Total Control
  MusicBands.qml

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

/** The music of the audio input as a device of Mappings: its bass, mids,
 *  treble and volume, each with its meter, gain, threshold and fall */
Panel {
    id: panel
    title: qsTr("The music (audio input)")
    headerItems: [
        Text { text: qsTr("Input"); color: Theme.textDim },
        AppSwitch {
            objectName: "musicOn"
            checked: Core.music.on
            onToggled: { Core.music.on = checked; checked = Qt.binding(() => Core.music.on) }
        }
    ]
    // (the input opens for its meters, and only while they are on screen)
    onVisibleChanged: Core.music.watched = visible
    Component.onCompleted: Core.music.watched = visible
    Component.onDestruction: Core.music.watched = false

    ColumnLayout {
        anchors { fill: parent; leftMargin: 12; rightMargin: 12; topMargin: 6; bottomMargin: 8 }
        spacing: 4
        Text {
            Layout.fillWidth: true
            text: qsTr("In Learn, choose what it drives and then Bass, Mids, Treble or Volume in the bar above. A fader follows its level; a button is held while it is over its threshold, the line. While the special effects are armed, it presses nothing.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        Repeater {
            model: 4
            RowLayout {
                id: band
                required property int index
                readonly property var info: Core.music.bands[index]
                readonly property real level: Core.music.levels[index]
                Layout.fillWidth: true
                spacing: 10
                Text { Layout.preferredWidth: 80; text: band.info.name; color: Theme.text; font.weight: Font.DemiBold; elide: Text.ElideRight }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 60
                    implicitHeight: 14
                    radius: 3
                    color: Theme.surfaceRaised
                    Rectangle {
                        width: parent.width * band.level
                        height: parent.height
                        radius: 3
                        color: band.level >= band.info.threshold / 100 ? Theme.success : Theme.accent
                    }
                    Rectangle { x: parent.width * band.info.threshold / 100 - 1; width: 2; height: parent.height; color: Theme.text }
                }
                Repeater {
                    model: [{ key: "gain", name: qsTr("Gain"), from: 25, to: 400, step: 5, unit: "%" },
                            { key: "threshold", name: qsTr("Threshold"), from: 5, to: 100, step: 5, unit: "%" },
                            { key: "fall", name: qsTr("Fall"), from: 50, to: 2000, step: 50, unit: "ms" }]
                    RowLayout {
                        id: setting
                        required property var modelData
                        spacing: 4
                        Text { text: setting.modelData.name; color: Theme.textDim; font.pixelSize: Theme.fontSmall }
                        SpinBox {
                            objectName: "music-" + setting.modelData.key + "-" + band.index
                            implicitWidth: 128
                            implicitHeight: 28
                            from: setting.modelData.from
                            to: setting.modelData.to
                            stepSize: setting.modelData.step
                            editable: true
                            value: band.info[setting.modelData.key]
                            textFromValue: (value) => value + " " + setting.modelData.unit
                            valueFromText: (text) => parseInt(text) || from
                            onValueModified: Core.music.setBand(band.index, setting.modelData.key, value)
                        }
                    }
                }
            }
        }
    }
}
