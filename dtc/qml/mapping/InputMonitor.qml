/*
  DMX Total Control
  InputMonitor.qml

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
 * (barra de pestañas · ola 5) The messages in and out of the devices
 * (Core.mapping.monitor), newest first: Mapeos › «Monitor» and the page
 * «Monitor», the same monitor in both. The new messages go on top (the rows
 * being read stay where they are), the oldest go.
 */
Panel {
    id: box

    /** It reads only while this is true (on screen and the window not
     *  minimised, as Mapeos has it; the page «Monitor» gives its own): the
     *  whole list when it turns true, then the new messages, at most ten
     *  times a second (a flood of DMX input too); nothing while it is false */
    property bool shown: visible && Window.visibility !== Window.Minimized && Window.visibility !== Window.Hidden
    /** Narrow (the bottom of «Monitor» on a small window): the time
     *  without its milliseconds, a narrower column for the device */
    readonly property bool narrow: width < 560

    ListModel { id: rows }
    property int serial: 0
    function row(e) {
        return { msgTime: e.time || "", direction: e.direction || "", device: e.device || "",
                 msgText: e.text || "", value: e.value !== undefined ? e.value : 0 }
    }
    function read(all) {
        const list = Core.mapping.monitor
        let fresh = 0
        while (fresh < list.length && list[fresh].serial > serial)
            fresh++
        if (all || list.length === 0 || fresh === list.length || rows.count + fresh < list.length) {
            rows.clear()
            for (const e of list)
                rows.append(row(e))
        } else {
            for (let i = fresh - 1; i >= 0; i--)
                rows.insert(0, row(list[i]))
            if (rows.count > list.length)
                rows.remove(list.length, rows.count - list.length)
        }
        serial = list.length > 0 ? list[0].serial : serial
    }
    onShownChanged: if (shown) read(true)
    // (shown from the start: once the pages are in place)
    Component.onCompleted: Qt.callLater(() => { if (box.shown) box.read(true) })

    // the new messages: read 100 ms after the first one, still in sight
    Timer {
        id: throttle
        interval: 100
        onTriggered: if (box.shown) box.read(false)
    }
    Connections {
        target: Core.mapping
        enabled: box.shown
        function onMonitorChanged() { throttle.start() }
    }

    headerItems: [
        AppButton {
            text: qsTr("Clear")
            iconGlyph: Theme.iconEraser
            implicitHeight: 26
            onClicked: Core.mapping.clearMonitor()
        }
    ]

    ListView {
        id: messages
        objectName: "inputMessages"
        anchors { fill: parent; margins: 6 }
        clip: true
        model: rows
        ScrollBar.vertical: AppScrollBar {}
        delegate: RowLayout {
            id: messageRow
            required property string msgTime
            required property string direction
            required property string device
            required property string msgText
            required property int value
            width: messages.width
            height: 24
            spacing: box.narrow ? 8 : 12
            Text {
                objectName: "inputTime"
                Layout.preferredWidth: box.narrow ? 70 : 100
                // (narrow: hh:mm:ss, without the milliseconds)
                text: box.narrow ? messageRow.msgTime.replace(/\.\d+$/, "") : messageRow.msgTime
                color: Theme.textFaint
                font.family: Theme.monoFamily
                font.pixelSize: Theme.fontSmall
            }
            Text {
                Layout.preferredWidth: 40
                text: messageRow.direction === "in" ? "IN" : "OUT"
                color: messageRow.direction === "in" ? Theme.success : Theme.warning
                font.family: Theme.monoFamily
                font.pixelSize: Theme.fontSmall
                font.weight: Font.Bold
            }
            Text {
                Layout.preferredWidth: box.narrow ? Math.min(220, box.width * 0.28) : 220
                text: messageRow.device || qsTr("Keyboard")
                color: Theme.textDim
                elide: Text.ElideRight
                font.pixelSize: Theme.fontSmall
            }
            Text {
                Layout.fillWidth: true
                text: messageRow.msgText
                color: Theme.text
                elide: Text.ElideRight
                font.family: Theme.monoFamily
                font.pixelSize: Theme.fontSmall
            }
            Text {
                Layout.preferredWidth: 50
                text: messageRow.value
                color: Theme.text
                horizontalAlignment: Text.AlignRight
                font.family: Theme.monoFamily
                font.pixelSize: Theme.fontSmall
            }
        }
        Text {
            objectName: "inputEmpty"
            anchors.centerIn: parent
            width: parent.width - 40
            visible: messages.count === 0
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: qsTr("Move a control of an enabled device to see its messages")
            color: Theme.textDim
        }
    }
}
