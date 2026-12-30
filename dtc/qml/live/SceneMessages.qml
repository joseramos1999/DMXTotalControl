/*
  DMX Total Control
  SceneMessages.qml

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

/** The OSC and MIDI messages a scene sends when it starts and when it stops */
Popup {
    id: dialog
    objectName: "sceneMessages"

    property int functionId: -1
    property string sceneName: ""
    property var lists: ({ start: [], stop: [] })

    function edit(fid, name) {
        functionId = fid
        sceneName = name
        lists = Core.messages.ofScene(fid)
        open()
    }
    function change(when, list) {
        let all = Object.assign({}, lists)
        all[when] = list
        Core.messages.setOfScene(functionId, all)
        lists = Core.messages.ofScene(functionId)
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 460
    height: Math.min(620, parent ? parent.height - 40 : 620)
    modal: true
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    contentItem: ColumnLayout {
        spacing: 12
        Text {
            Layout.fillWidth: true
            text: qsTr("Messages of “%1”").arg(dialog.sceneName)
            color: Theme.text
            font.pixelSize: Theme.fontLarge
            font.weight: Font.Bold
            elide: Text.ElideRight
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("To another program, such as the video. They go wherever the scene starts or stops from.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        Flickable {
            id: flick
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: whens.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar {}
            ColumnLayout {
                id: whens
                width: flick.width - 12
                spacing: 10
                Repeater {
                    model: ["start", "stop"]
                    ColumnLayout {
                        id: when
                        required property string modelData
                        readonly property var list: dialog.lists[modelData] || []
                        Layout.fillWidth: true
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                Layout.fillWidth: true
                                text: when.modelData === "start" ? qsTr("When it starts") : qsTr("When it stops")
                                color: Theme.text
                                font.weight: Font.Bold
                            }
                            Repeater {
                                model: ["sendOsc", "sendMidi"]
                                AppButton {
                                    required property string modelData
                                    objectName: when.modelData + "-" + modelData
                                    text: modelData === "sendOsc" ? "OSC" : "MIDI"
                                    iconGlyph: Theme.iconPlus
                                    implicitHeight: 28
                                    onClicked: { commitEdits(); dialog.change(when.modelData, when.list.concat([Core.messages.defaults(modelData)])) }
                                }
                            }
                        }
                        Text {
                            visible: when.list.length === 0
                            text: qsTr("Nothing")
                            color: Theme.textFaint
                        }
                        Repeater {
                            // (their number: an edit keeps the fields)
                            model: when.list.length
                            RowLayout {
                                id: row
                                required property int index
                                Layout.fillWidth: true
                                spacing: 6
                                MessageFields {
                                    Layout.fillWidth: true
                                    message: when.list[row.index] || ({})
                                    onEdited: (values) => dialog.change(when.modelData,
                                        when.list.map((m, i) => i === row.index ? Object.assign({}, m, values) : m))
                                }
                                AppButton {
                                    Layout.alignment: Qt.AlignTop
                                    implicitWidth: 30
                                    implicitHeight: 28
                                    flat: true
                                    iconGlyph: Theme.iconClose
                                    ToolTip.text: qsTr("Remove")
                                    ToolTip.visible: hovered
                                    ToolTip.delay: 500
                                    onClicked: { commitEdits(); dialog.change(when.modelData, when.list.filter((m, i) => i !== row.index)) }
                                }
                            }
                        }
                    }
                }
            }
        }
        AppButton {
            objectName: "messagesClose"
            Layout.alignment: Qt.AlignRight
            text: qsTr("Close")
            onClicked: { commitEdits(); dialog.close() }
        }
    }
}
