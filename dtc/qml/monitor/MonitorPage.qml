/*
  DMX Total Control
  MonitorPage.qml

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

/**
 * (barra de pestañas · ola 5) «Monitor»: what goes out by DMX (the levels
 * of a universe with the names of the fixtures and the marks of the safety),
 * what is playing and what comes in from the devices. Only to look at:
 * nothing here changes the show or the stage, so it is never locked.
 */
Item {
    id: page

    /** It reads only while it is seen: on screen (not another page, not the
     *  kiosk) and the window not minimised. Every part reads by this; nothing
     *  else of the page reads the backend */
    readonly property bool reading: visible && Window.visibility !== Window.Minimized && Window.visibility !== Window.Hidden

    ColumnLayout {
        anchors { fill: parent; margins: 16 }
        spacing: 12

        // header
        Column {
            Layout.fillWidth: true
            Text {
                width: parent.width
                elide: Text.ElideRight
                text: qsTr("Monitor")
                color: Theme.text
                font.pixelSize: Theme.fontTitle
                font.weight: Font.Bold
            }
            Text {
                width: parent.width
                elide: Text.ElideRight
                text: qsTr("What goes out by DMX, what comes in and what is playing")
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
                HoverHandler { id: subtitleHover }
                ToolTip.text: text
                ToolTip.visible: truncated && subtitleHover.hovered
                ToolTip.delay: 500
            }
        }

        Panel {
            objectName: "dmxPanel"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            title: qsTr("DMX output")

            DmxMonitor {
                objectName: "dmxMonitor"
                anchors { fill: parent; margins: 8 }
                names: true
                reading: page.reading
            }
        }

        RowLayout {
            id: bottomRow
            objectName: "bottomRow"
            Layout.fillWidth: true
            // (its panels fill its height: it would take the room of the DMX
            // output as a layout that fills)
            Layout.fillHeight: false
            Layout.preferredHeight: Math.max(180, Math.round(page.height * 0.36))
            spacing: 12

            PlayingList {
                objectName: "playingList"
                Layout.fillHeight: true
                Layout.preferredWidth: Math.round((bottomRow.width - bottomRow.spacing) * 0.45)
                title: qsTr("What is playing")
                reading: page.reading
            }
            InputMonitor {
                objectName: "inputMonitor"
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: qsTr("Inputs")
                shown: page.reading
            }
        }
    }
}
