/*
  DMX Total Control
  MessageFields.qml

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
 * What an OSC or MIDI message to another program says and where it goes
 * (Core.messages): in a mapping, a SHOW button, a cue and a scene
 */
GridLayout {
    id: fields

    /** { target "sendOsc" or "sendMidi", ...} */
    property var message: ({})
    /** What changed of it */
    signal edited(var values)

    readonly property bool midi: message.target === "sendMidi"
    readonly property var given: Core.messages.defaults(midi ? "sendMidi" : "sendOsc")
    function text(key) {
        const v = message[key] !== undefined ? message[key] : given[key]
        return v === undefined ? "" : String(v)
    }
    function change(key, value) {
        if (text(key) === String(value))
            return
        let values = {}
        values[key] = value
        edited(values)
    }
    // the MIDI devices with their feedback on, and the one it has if it isn't
    readonly property var deviceOn: Core.mapping.devices.filter(d => d.kind === "midi" && d.enabled && d.feedback)
                                                        .map(d => ({ key: d.key, name: d.name }))
    readonly property bool deviceThere: deviceOn.some(d => d.key === text("midiDevice"))
    readonly property var deviceList: deviceThere || text("midiDevice") === ""
                                      ? deviceOn : deviceOn.concat([{ key: text("midiDevice"), name: qsTr("%1 (off)").arg(text("midiDevice").replace(/^[^|]*\|/, "")) }])
    readonly property var kinds: ["note", "cc", "program"]

    columns: 2
    columnSpacing: 8
    rowSpacing: 6

    component Caption: Text {
        color: Theme.textDim
        font.pixelSize: Theme.fontSmall
    }
    component Field: TextField {
        required property string key
        Layout.fillWidth: true
        implicitHeight: 28
        color: Theme.text
        text: fields.text(key)
        onEditingFinished: fields.change(key, text)
    }
    component NumberBox: SpinBox {
        required property string key
        implicitWidth: 96
        implicitHeight: 28
        editable: true
        // (a port, a note: without the thousands)
        textFromValue: (value) => String(value)
        valueFromText: (text) => parseInt(text) || from
        value: parseInt(fields.text(key)) || 0
        onValueModified: fields.change(key, value)
    }

    // OSC
    Caption { visible: !fields.midi; text: qsTr("Address") }
    Field { id: pathField; objectName: "oscPath"; visible: !fields.midi; key: "oscPath"; placeholderText: "/layer1/clip2" }
    Caption { visible: !fields.midi; text: qsTr("Value") }
    Field {
        objectName: "oscValue"
        visible: !fields.midi
        key: "oscValue"
        placeholderText: qsTr("None")
        ToolTip.text: qsTr("1 is a whole number, 0.5 a decimal, anything else a text")
        ToolTip.visible: hovered
        ToolTip.delay: 500
    }
    Caption { visible: !fields.midi; text: qsTr("IP") }
    Field { objectName: "oscHost"; visible: !fields.midi; key: "oscHost" }
    Caption { visible: !fields.midi; text: qsTr("Port") }
    NumberBox { objectName: "oscPort"; visible: !fields.midi; key: "oscPort"; from: 1; to: 65535 }

    // MIDI
    Caption { visible: fields.midi; text: qsTr("Device") }
    ComboBox {
        objectName: "midiDevice"
        visible: fields.midi
        Layout.fillWidth: true
        implicitHeight: 28
        textRole: "name"
        model: fields.deviceList
        displayText: currentIndex < 0 ? qsTr("Choose…") : currentText
        currentIndex: fields.deviceList.findIndex(d => d.key === fields.text("midiDevice"))
        onModelChanged: currentIndex = Qt.binding(() => fields.deviceList.findIndex(d => d.key === fields.text("midiDevice")))
        onActivated: (i) => fields.change("midiDevice", fields.deviceList[i].key)
    }
    Caption {
        Layout.columnSpan: 2
        Layout.fillWidth: true
        visible: fields.midi && !fields.deviceThere
        text: qsTr("Turn on its input and its feedback in Mappings › Devices")
        color: Theme.readable(Theme.warning)
        wrapMode: Text.WordWrap
    }
    Caption { visible: fields.midi; text: qsTr("Message") }
    ComboBox {
        objectName: "midiKind"
        visible: fields.midi
        Layout.fillWidth: true
        implicitHeight: 28
        model: [qsTr("Note"), qsTr("Control (CC)"), qsTr("Program change")]
        currentIndex: Math.max(0, fields.kinds.indexOf(fields.text("midiKind")))
        onActivated: (i) => fields.change("midiKind", fields.kinds[i])
    }
    Caption { visible: fields.midi; text: qsTr("Channel") }
    NumberBox { objectName: "midiChannel"; visible: fields.midi; key: "midiChannel"; from: 1; to: 16 }
    Caption { visible: fields.midi; text: qsTr("Number") }
    NumberBox { objectName: "midiNumber"; visible: fields.midi; key: "midiNumber"; from: 0; to: 127 }
    Caption { visible: fields.midi && fields.text("midiKind") !== "program"; text: qsTr("Value") }
    NumberBox { objectName: "midiValue"; visible: fields.midi && fields.text("midiKind") !== "program"; key: "midiValue"; from: 0; to: 127 }

    AppButton {
        objectName: "sendNow"
        Layout.columnSpan: 2
        text: qsTr("Send it now")
        implicitHeight: 28
        enabled: fields.midi ? fields.deviceThere : pathField.text.trim() !== ""
        onClicked: { commitEdits(); Core.messages.send(fields.message) }
    }
}
