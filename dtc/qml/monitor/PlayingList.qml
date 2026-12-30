/*
  DMX Total Control
  PlayingList.qml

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
 * (barra de pestañas · ola 5) «Lo que suena» of the page «Monitor»: what
 * plays on its own (Core.playingNow: the rule of Stop all), a row each, with
 * its type, where it comes from, its cue and its level. Only to look at: no
 * buttons (Stop all, its group or its playback stop it).
 */
Panel {
    id: box

    /** It reads only while this is true: four times a second, the rows
     *  changed in place; nothing while it is false (the last rows kept) */
    property bool reading: visible

    ListModel { id: rows }
    function rowOf(p) {
        return { fid: Number(p.id), name: p.name || "", type: p.type || "", level: Number(p.level) || 0,
                 paused: !!p.paused, group: p.group || "", playback: !!p.playback, held: !!p.held,
                 flash: !!p.flash, cue: p.cue || "", cueName: p.cueName || "" }
    }
    function read() {
        const list = Core.playingNow()
        for (let i = 0; i < list.length; i++) {
            if (i < rows.count)
                rows.set(i, rowOf(list[i]))
            else
                rows.append(rowOf(list[i]))
        }
        if (rows.count > list.length)
            rows.remove(list.length, rows.count - list.length)
    }
    /** The second line of a row: its type, its pause, where it comes from,
     *  its cue (the pause next to the type: never cut off with the rest on a
     *  narrow window) */
    function infoOf(row) {
        const parts = [Theme.typeLabel(row.type)]
        if (row.paused)
            parts.push(qsTr("Paused"))
        if (row.group.length > 0)
            parts.push(qsTr("Group %1").arg(row.group))
        if (row.playback)
            parts.push(qsTr("Playback"))
        if (row.held)
            parts.push(qsTr("SHOW fader"))
        if (row.flash)
            parts.push(qsTr("Flash"))
        if (row.cue.length > 0)
            parts.push(qsTr("Cue %1").arg(row.cue) + (row.cueName.length > 0 ? " · " + row.cueName : ""))
        return parts.join(" · ")
    }

    Timer {
        interval: 250
        repeat: true
        running: box.reading
        triggeredOnStart: true
        onTriggered: box.read()
    }

    ListView {
        id: list
        objectName: "playingRows"
        anchors { fill: parent; margins: 6 }
        clip: true
        model: rows
        spacing: 2
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: AppScrollBar {}
        delegate: Item {
            id: playing
            required property int index
            required property int fid
            required property string name
            required property string type
            required property real level
            required property bool paused
            required property string group
            required property bool playback
            required property bool held
            required property bool flash
            required property string cue
            required property string cueName
            objectName: "playing-" + fid
            width: list.width
            height: 44

            Rectangle {
                anchors.fill: parent
                radius: 4
                color: Theme.surfaceRaised
            }
            // the colour of its type
            Rectangle {
                width: 4
                height: parent.height - 8
                anchors { left: parent.left; leftMargin: 4; verticalCenter: parent.verticalCenter }
                radius: 2
                color: Theme.functionColor(playing.type)
            }
            RowLayout {
                anchors { fill: parent; leftMargin: 16; rightMargin: 10 }
                spacing: 10
                IconLabel {
                    Layout.preferredWidth: 18
                    icon: Theme.typeIcon(playing.type)
                    size: 13
                    color: Theme.textDim
                }
                Column {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 40
                    spacing: 2
                    Text {
                        objectName: "playingName"
                        width: parent.width
                        elide: Text.ElideRight
                        text: playing.name
                        color: Theme.text
                        font.weight: Font.Bold
                    }
                    Text {
                        objectName: "playingInfo"
                        width: parent.width
                        elide: Text.ElideRight
                        text: box.infoOf(playing)
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                    }
                }
                // its level (before the GM)
                Rectangle {
                    Layout.preferredWidth: 64
                    Layout.preferredHeight: 6
                    radius: 3
                    color: Theme.background
                    Rectangle {
                        width: parent.width * Math.max(0, Math.min(1, playing.level))
                        height: parent.height
                        radius: 3
                        color: Theme.accent
                    }
                }
                Text {
                    objectName: "playingLevel"
                    Layout.preferredWidth: 40
                    horizontalAlignment: Text.AlignRight
                    text: qsTr("%1 %").arg(Math.round(playing.level * 100))
                    color: Theme.text
                    font.family: Theme.monoFamily
                    font.pixelSize: Theme.fontSmall
                }
            }
        }
        Text {
            objectName: "playingEmpty"
            anchors.centerIn: parent
            width: parent.width - 40
            visible: list.count === 0
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: qsTr("Nothing is playing")
            color: Theme.textDim
        }
    }
}
