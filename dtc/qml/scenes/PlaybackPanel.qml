/*
  DMX Total Control
  PlaybackPanel.qml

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
 * How a scene plays: fades, cycle,
 * staggered fade, driving mode with divisions, loops and what comes after
 * them, start mode. Saved in the scene.
 */
Panel {
    id: panel

    property var info: ({})

    readonly property int fid: info.id !== undefined ? info.id : -1
    readonly property string type: info.type || ""
    readonly property bool dynamic: ["Sequence", "EFX", "RGBMatrix", "Chaser", "CurveFX", "FXScene", "Collection", "Cuelist"].indexOf(type) >= 0
    // a cuelist: its own options (the times are in its cues)
    readonly property bool cuelist: type === "Cuelist"
    readonly property bool timed: ["EFX", "RGBMatrix", "CurveFX"].indexOf(type) >= 0
    readonly property bool hasLoops: ["Sequence", "EFX", "RGBMatrix", "Chaser", "CurveFX"].indexOf(type) >= 0
    readonly property bool staggers: type === "Scene" || type === "Sequence"
    // a static or FX scene: times of its own for each attribute, open once it has one
    readonly property bool timesAttributes: type === "Scene" || type === "FXScene"
    readonly property bool ownTimes: hasOwnTimes()
    property bool timesOpen: false
    onFidChanged: timesOpen = hasOwnTimes()
    // (the last one taken off: the table stays open)
    onOwnTimesChanged: if (ownTimes) timesOpen = true

    readonly property var drives: ["off", "bpm", "beatgo", "pulse"]
    readonly property var driveNames: [qsTr("Duration"), qsTr("BPM"), qsTr("BeatGO"), qsTr("Pulse")]

    // the other scenes, to jump to
    readonly property var jumpTargets: {
        let list = [{ id: -1, name: qsTr("Nothing") }, { id: -2, name: qsTr("Next scene of the group") },
                    { id: -3, name: qsTr("Previous scene of the group") }]
        for (let f of Core.functions)
            if (f.id !== panel.fid)
                list.push({ id: f.id, name: f.name })
        return list
    }

    function set(key, value) { Core.effects.setPlayback(fid, key, value) }
    function hasOwnTimes() {
        return (info.attributeTimes || []).some(t => t.delay >= 0 || t.fadeIn >= 0 || t.fadeOut >= 0 || t.curve !== "")
    }

    implicitHeight: (cuelist ? cuelistOptions.implicitHeight : grid.implicitHeight) + 20

    CuelistOptions {
        id: cuelistOptions
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
        visible: panel.cuelist
        info: panel.info
    }

    GridLayout {
        id: grid
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
        visible: !panel.cuelist
        columns: 2
        columnSpacing: 24
        rowSpacing: 8

        // ---------------------------------------------------------------- times
        // (each time with its name: a narrow window has them in two lines)
        Flow {
            Layout.columnSpan: 2
            Layout.fillWidth: true
            spacing: 10

            Row {
                visible: panel.type !== "Sequence" && panel.type !== "Collection"
                spacing: 10
                Text { height: fadeInSpin.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Fade in"); color: Theme.textDim }
                TimeSpin {
                    id: fadeInSpin
                    beats: panel.info.drive === "bpm"
                    engineValue: panel.info.fadeIn || 0
                    onEdited: (v) => Core.effects.setTiming(panel.fid, v, -1, -1)
                }
            }
            Row {
                visible: panel.type !== "Sequence" && panel.type !== "Collection"
                spacing: 10
                Text { height: fadeInSpin.height; verticalAlignment: Text.AlignVCenter; text: qsTr("Fade out"); color: Theme.textDim }
                TimeSpin {
                    beats: panel.info.drive === "bpm"
                    engineValue: panel.info.fadeOut || 0
                    onEdited: (v) => Core.effects.setTiming(panel.fid, -1, v, -1)
                }
            }
            Row {
                visible: panel.timed
                spacing: 10
                Text {
                    height: fadeInSpin.height
                    verticalAlignment: Text.AlignVCenter
                    text: panel.type === "RGBMatrix" ? qsTr("Step time") : qsTr("Cycle time")
                    color: Theme.textDim
                }
                TimeSpin {
                    beats: panel.info.drive === "bpm"
                    engineValue: panel.info.duration || 0
                    onEdited: (v) => Core.effects.setTiming(panel.fid, -1, -1, v)
                }
            }
            Row {
                visible: panel.staggers
                spacing: 10
                Text {
                    height: fadeInSpin.height
                    verticalAlignment: Text.AlignVCenter
                    text: qsTr("Staggered fade")
                    color: Theme.textDim
                    ToolTip.text: qsTr("Each fixture starts its fade this long after the previous one, in selection order")
                    ToolTip.visible: staggerMouse.containsMouse
                    MouseArea { id: staggerMouse; anchors.fill: parent; hoverEnabled: true }
                }
                TimeSpin {
                    engineValue: panel.info.stagger || 0
                    onEdited: (v) => panel.set("stagger", v)
                }
            }
            AppButton {
                visible: panel.timesAttributes
                text: qsTr("Times per attribute")
                highlighted: panel.ownTimes || panel.timesOpen
                ToolTip.text: qsTr("Intensity, colour, position and beam, each with its own delay, fades and curve. They win over the crossfade of the group")
                ToolTip.visible: hovered
                ToolTip.delay: 500
                // (with times of its own they are always on view)
                onClicked: panel.timesOpen = !panel.timesOpen
            }
        }

        AttributeTimes {
            Layout.columnSpan: 2
            visible: panel.timesAttributes && (panel.ownTimes || panel.timesOpen)
            info: panel.info
        }

        // speed: slow on the left (a cycle a minute), fast on the right (ten a second)
        RowLayout {
            Layout.columnSpan: 2
            visible: panel.timed
            spacing: 10
            Text { text: qsTr("Speed"); color: Theme.textDim; visible: panel.timed && panel.info.drive !== "bpm" }
            HSlider {
                visible: panel.timed && panel.info.drive !== "bpm"
                implicitWidth: 170
                from: 0; to: 1
                resetValue: Math.log(60) / Math.log(600)
                value: Math.log(60000 / Math.max(100, Math.min(60000, panel.info.duration || 1000))) / Math.log(600)
                onMoved: Core.effects.setTiming(panel.fid, -1, -1, Math.round(60000 / Math.pow(600, value)))
                ToolTip.text: qsTr("Speed of the effect (double click: one cycle a second)")
                ToolTip.visible: hovered
                ToolTip.delay: 600
            }
            AppButton {
                visible: panel.timed
                text: "×½"
                implicitHeight: 28
                flat: true
                ToolTip.text: qsTr("Half as fast")
                ToolTip.visible: hovered
                onClicked: Core.effects.setTiming(panel.fid, -1, -1, Math.min(600000, (panel.info.duration || 1000) * 2))
            }
            AppButton {
                visible: panel.timed
                text: "×2"
                implicitHeight: 28
                flat: true
                ToolTip.text: qsTr("Twice as fast")
                ToolTip.visible: hovered
                onClicked: Core.effects.setTiming(panel.fid, -1, -1, Math.max(20, Math.round((panel.info.duration || 1000) / 2)))
            }
        }

        // ---------------------------------------------------------------- driving
        RowLayout {
            visible: panel.dynamic && panel.type !== "Collection" && panel.type !== "FXScene"
            spacing: 8
            Text { text: qsTr("Driven by"); color: Theme.textDim }
            Row {
                spacing: 0
                Repeater {
                    model: panel.drives
                    AppButton {
                        required property int index
                        required property string modelData
                        text: panel.driveNames[index]
                        implicitHeight: 28
                        highlighted: (panel.info.drive || "off") === modelData
                        onClicked: panel.set("drive", modelData)
                    }
                }
            }
            Text {
                visible: panel.timed && (panel.info.drive === "beatgo" || panel.info.drive === "pulse")
                text: qsTr("Divisions")
                color: Theme.textDim
                leftPadding: 6
            }
            AppButton {
                visible: panel.timed && (panel.info.drive === "beatgo" || panel.info.drive === "pulse")
                text: "/2"; implicitHeight: 28; flat: true
                onClicked: panel.set("divisions", Math.max(1, Math.floor((panel.info.divisions || 4) / 2)))
            }
            Text {
                visible: panel.timed && (panel.info.drive === "beatgo" || panel.info.drive === "pulse")
                text: panel.info.divisions || 4
                color: Theme.text
                font.family: Theme.monoFamily
                horizontalAlignment: Text.AlignHCenter
                Layout.preferredWidth: 24
            }
            AppButton {
                visible: panel.timed && (panel.info.drive === "beatgo" || panel.info.drive === "pulse")
                text: "×2"; implicitHeight: 28; flat: true
                onClicked: panel.set("divisions", Math.min(64, (panel.info.divisions || 4) * 2))
            }
        }

        RowLayout {
            visible: panel.dynamic
            spacing: 8
            Text { text: qsTr("Start"); color: Theme.textDim }
            ComboBox {
                Layout.preferredWidth: 220
                model: [qsTr("Playing"), qsTr("Paused, press again to play")]
                currentIndex: panel.info.startMode === "paused" ? 1 : 0
                onActivated: (i) => panel.set("startMode", i === 1 ? "paused" : "play")
            }
        }

        // its own rhythm: presses in a row of its button (steps, and FX at
        // the BPM of the show; a cuelist has it in its own options)
        RowLayout {
            Layout.columnSpan: 2
            visible: !!panel.info.tappable && !panel.cuelist
            spacing: 8
            Text {
                text: qsTr("Tapped rhythm")
                color: Theme.textDim
                ToolTip.text: panel.type === "FXScene"
                              ? qsTr("Press its button several times in a row (Live, SHOW, a mapping): the first press starts the cycle of its FX at the BPM of the show again, each next one takes them to the next beat, and they do a cycle on each beat, at that rhythm")
                              : qsTr("Press its button several times in a row (Live, SHOW, a mapping): a step on each beat, at that rhythm")
                ToolTip.visible: tapMouse.containsMouse
                ToolTip.delay: 500
                MouseArea { id: tapMouse; anchors.fill: parent; hoverEnabled: true }
            }
            TapRhythm {
                fx: panel.type === "FXScene"
                period: panel.info.tap || 0
                onEdited: (ms) => panel.set("tap", ms)
            }
        }

        // ---------------------------------------------------------------- loops
        RowLayout {
            Layout.columnSpan: 2
            visible: panel.hasLoops
            spacing: 8

            Text { text: qsTr("Plays"); color: Theme.textDim }
            ComboBox {
                id: loopMode
                Layout.preferredWidth: 150
                model: [qsTr("Always"), qsTr("N times")]
                currentIndex: (panel.info.loops || 0) > 0 ? 1 : 0
                onActivated: (i) => panel.set("loops", i === 1 ? 1 : 0)
            }
            SpinBox {
                visible: (panel.info.loops || 0) > 0
                from: 1; to: 999; editable: true
                value: panel.info.loops || 1
                onValueModified: panel.set("loops", value)
            }
            Text { visible: (panel.info.loops || 0) > 0; text: qsTr("then"); color: Theme.textDim; leftPadding: 6 }
            ComboBox {
                visible: (panel.info.loops || 0) > 0
                Layout.preferredWidth: 190
                model: [qsTr("Release it"), qsTr("Hold the last frame")]
                currentIndex: panel.info.endAction === "pause" ? 1 : 0
                onActivated: (i) => panel.set("endAction", i === 1 ? "pause" : "release")
            }
            Item { Layout.fillWidth: true }
        }
        // (on a row of its own: the scene names are long)
        RowLayout {
            Layout.columnSpan: 2
            visible: panel.hasLoops && (panel.info.loops || 0) > 0
            spacing: 8
            Text { text: qsTr("and play"); color: Theme.textDim }
            ComboBox {
                visible: (panel.info.loops || 0) > 0
                Layout.preferredWidth: 230
                textRole: "name"
                model: panel.jumpTargets
                currentIndex: Math.max(0, panel.jumpTargets.findIndex(t => t.id === panel.info.jumpTo))
                onActivated: (i) => panel.set("jumpTo", panel.jumpTargets[i].id)
            }
            Item { Layout.fillWidth: true }
        }
    }
}
