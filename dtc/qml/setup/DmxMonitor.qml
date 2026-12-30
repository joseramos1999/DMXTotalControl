/*
  DMX Total Control
  DmxMonitor.qml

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
import "../components/dmxnames.js" as Names

/** Live DMX levels of a universe, as they leave the application (Salidas ›
 *  «Niveles DMX», the page «Monitor») */
Item {
    id: monitor

    property int universe: 0
    /** The universe it shows and reads: $universe, the last one when there
     *  are fewer now (removed in Salidas, another show opened) */
    readonly property int shownUniverse: Math.max(0, Math.min(universe, Core.io.universes.length - 1))
    property var values: []
    property bool percent: false
    /** (barra de pestañas · ola 5) It reads only while this is true (on
     *  screen and the window not minimised, as Salidas has it; the page
     *  «Monitor» gives its own): no levels, no marks, no fixtures read while
     *  it is false (the last levels kept) */
    property bool reading: visible && Window.visibility !== Window.Minimized && Window.visibility !== Window.Hidden
    /** ... the name of each fixture over its channels («Nombres de los
     *  fixtures»: on in «Monitor», off in Salidas until ticked) */
    property bool names: false
    readonly property int columns: 32

    // the fixtures of the show, read only while it reads (a change of the
    // patch while it is hidden reads nothing)
    readonly property var fixtures: reading ? Core.patch.fixtures : []
    // the fixture of each channel, to show who uses each address
    readonly property var owners: Names.owners(fixtures, shownUniverse)
    readonly property var ownerNames: owners.map(k => k >= 0 ? String(fixtures[k].name || "") : "")
    // the names over the channels, one band each run of a fixture on a row
    readonly property var runs: names ? Names.runs(fixtures, shownUniverse, columns) : []

    // parked channels and protected special effects, as the output has them
    readonly property var marks: {
        if (!reading)
            return ({})
        Core.safety.revision
        return Core.safety.channelMarks(shownUniverse)
    }
    readonly property bool hasMarks: Object.keys(marks).length > 0

    Timer {
        interval: 100
        repeat: true
        running: monitor.reading
        triggeredOnStart: true
        onTriggered: monitor.values = Core.io.channelValues(monitor.shownUniverse)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Text { text: qsTr("Universe"); color: Theme.textDim }
            ComboBox {
                objectName: "universeBox"
                Layout.preferredWidth: 220
                model: Core.io.universes.map(u => (u.index + 1) + " — " + u.name)
                currentIndex: monitor.shownUniverse
                onActivated: (i) => monitor.universe = i
            }
            Item { Layout.fillWidth: true }
            CheckBox {
                objectName: "namesBox"
                text: qsTr("Fixture names")
                checked: monitor.names
                onToggled: monitor.names = checked
            }
            CheckBox {
                text: qsTr("Show as %")
                checked: monitor.percent
                onToggled: monitor.percent = checked
            }
            // (it shortens on a narrow window: the boxes always fit)
            Text {
                Layout.fillWidth: true
                Layout.maximumWidth: implicitWidth
                elide: Text.ElideRight
                text: qsTr("Hover a channel to see its fixture")
                color: Theme.textFaint
                font.pixelSize: Theme.fontSmall
            }
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentHeight: grid.height
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar {}

            Grid {
                id: grid
                width: parent.width
                columns: monitor.columns
                spacing: 2
                readonly property real cell: (width - (monitor.columns - 1) * spacing) / monitor.columns
                // with the names: a band on top of each cell for them
                readonly property int band: monitor.names ? 14 : 0
                readonly property int cellHeight: monitor.names ? 50 : 36

                Repeater {
                    model: 512
                    delegate: Rectangle {
                        id: cellRect
                        required property int index
                        objectName: "cell-" + index
                        readonly property int value: monitor.values.length > index ? monitor.values[index] : 0
                        readonly property string owner: monitor.ownerNames[index] || ""
                        readonly property var mark: monitor.marks[index]
                        // (the show stop puts its own value above a park; a
                        // fade to black takes a parked intensity down)
                        readonly property bool stopMark: !!mark && (mark.kind === "showStop" || (mark.kind === "park" && mark.showStop))
                        readonly property string markText: !mark ? ""
                            : mark.kind === "showStop"
                            ? " · " + (mark.hold ? qsTr("show stop: it stays where it is") : qsTr("show stop"))
                            : mark.kind === "park"
                            ? " · " + (mark.showStop ? qsTr("parked at %1, under the show stop").arg(mark.value)
                                       : mark.ramp ? qsTr("parked at %1, going down with the fade to black").arg(mark.value)
                                       : qsTr("parked at %1").arg(mark.value))
                              + (mark.inBlackout ? " · " + qsTr("also in blackout") : "")
                            : " · " + (mark.parked ? qsTr("protected special effect, parked off")
                                       : mark.armed ? qsTr("protected special effect (armed)")
                                       : qsTr("protected special effect (disarmed: 0 goes out)"))
                        // the colour it shows, for its text
                        readonly property color shown: Theme.fill(Theme.mix(Theme.background, Theme.accent, 0.08 + 0.8 * value / 255))

                        width: grid.cell
                        height: grid.cellHeight
                        radius: 3
                        color: shown
                        border.color: owner.length ? Theme.borderStrong : "transparent"

                        Text {
                            anchors { top: parent.top; left: parent.left; margins: 2; topMargin: grid.band + 2 }
                            text: cellRect.index + 1
                            font.pixelSize: 8
                            color: Theme.readableOn(Theme.textFaint, cellRect.shown)
                        }
                        // a lock: parked; a shield: a protected special effect;
                        // a hand: what the show stop puts now (parked or not)
                        IconLabel {
                            objectName: "mark-" + cellRect.index
                            visible: !!cellRect.mark
                            anchors { top: parent.top; right: parent.right; margins: 2; topMargin: grid.band + 2 }
                            icon: cellRect.stopMark ? Theme.iconHand
                                : cellRect.mark && (cellRect.mark.kind === "park" || cellRect.mark.parked) ? Theme.iconLock : Theme.iconShield
                            size: 8
                            color: Theme.readable(cellRect.stopMark ? Theme.danger
                                                  : !cellRect.mark || cellRect.mark.kind === "park" || cellRect.mark.parked ? Theme.warning
                                                  : cellRect.mark.armed ? Theme.danger : Theme.textDim, cellRect.shown)
                        }
                        Text {
                            anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter; bottomMargin: 2 }
                            text: monitor.percent ? Math.round(cellRect.value * 100 / 255) : cellRect.value
                            font.family: Theme.monoFamily
                            font.pixelSize: 10
                            color: cellRect.value > 0 ? Theme.textOver(cellRect.shown) : Theme.textFaint
                        }

                        MouseArea { id: cellMouse; anchors.fill: parent; hoverEnabled: true }
                        ToolTip.visible: cellMouse.containsMouse && owner.length > 0
                        ToolTip.text: qsTr("%1 — channel %2").arg(owner).arg(index + 1) + markText
                    }
                }
            }

            // («Nombres de los fixtures») the name of each fixture once over
            // its channels on each row, a line where its first channel is.
            // Over the cells, under the pointer: the cell keeps its tooltip
            Repeater {
                model: monitor.runs
                delegate: Rectangle {
                    id: run
                    required property var modelData
                    objectName: "run-" + modelData.row + "-" + modelData.col
                    readonly property string name: modelData.name
                    x: modelData.col * (grid.cell + grid.spacing)
                    y: modelData.row * (grid.cellHeight + grid.spacing)
                    width: modelData.span * grid.cell + (modelData.span - 1) * grid.spacing
                    height: grid.band
                    radius: 2
                    color: Theme.surfaceRaised
                    Rectangle {
                        visible: run.modelData.first
                        width: 1
                        height: parent.height
                        color: Theme.borderStrong
                    }
                    Text {
                        anchors { fill: parent; leftMargin: 3; rightMargin: 2 }
                        verticalAlignment: Text.AlignVCenter
                        // (the middle goes: the end of «Dimmer 12» tells it
                        // from «Dimmer 13» on a band of one channel)
                        elide: Text.ElideMiddle
                        text: run.name
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall - 1
                    }
                }
            }
        }

        // what the marks of the cells say
        Row {
            objectName: "legend"
            Layout.fillWidth: true
            visible: monitor.hasMarks
            spacing: 18
            Repeater {
                model: [
                    { glyph: Theme.iconLock, tint: Theme.warning, text: qsTr("Parked") },
                    { glyph: Theme.iconShield, tint: Theme.danger, text: qsTr("Protected special effect") },
                    { glyph: Theme.iconHand, tint: Theme.danger, text: qsTr("Show stop") }
                ]
                delegate: Row {
                    id: entry
                    required property var modelData
                    spacing: 6
                    IconLabel {
                        anchors.verticalCenter: parent.verticalCenter
                        icon: entry.modelData.glyph
                        size: 10
                        color: Theme.readable(entry.modelData.tint)
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: entry.modelData.text
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }
        }
    }
}
