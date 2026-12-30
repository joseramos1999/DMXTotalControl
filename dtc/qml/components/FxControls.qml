/*
  DMX Total Control
  FxControls.qml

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
import "fxshapes.js" as Shapes

/**
 * The controls of one FX: the FX (shape, swing, speed, multiplier)
 * and the FX timing (chips, wave or step per X, grouping, order, wait,
 * phase). Pan/tilt FX have a figure, a swing for each axis, rotation and
 * inversions.
 */
ColumnLayout {
    id: controls

    /** The FX: a layer map (mode, swing, bpm... panTilt) */
    property var fx: ({})
    /** How many sets its fixtures make (for "all" and the limits) */
    property int sets: 1
    /** Only some fixtures of the FX are edited: their shape is theirs, the
     *  speed and the timing are the whole FX's */
    property bool partial: false
    /** The rhythm tapped on the button of its scene (BPM), 0: none. At the
     *  BPM of the show, the FX goes at it */
    property real tappedBpm: 0
    /** Whether the fixtures shown don't all share $key (fx.mixed): a button
     *  half lit, a value «mixed». Over several FX, their timing too */
    function mixed(key) { return !!(fx.mixed && fx.mixed[key]) }
    /** The fixtures shown are a selection (the programmer), not all the
     *  fixtures of the FX (the scene editor) */
    property bool selectionBased: false
    readonly property string mixedTip: selectionBased ? qsTr("Only some of the selected fixtures. A click turns it on for all of them")
                                                      : qsTr("Only some fixtures of this FX. A click turns it on for all of them")

    /** The user changed something */
    signal edit(var props)

    readonly property bool panTilt: !!fx.panTilt
    /** Its pattern over the 2D plan (FXScene::Plan), 0: none */
    readonly property int plan: mixed("plan") ? 0 : (fx.plan || 0)
    /** A dimmer FX on fixtures without a dimmer: it dims their colour */
    readonly property bool virtualDimmer: fx.param === "dimmer" && (fx.virtualCount || 0) > 0
    readonly property string virtualTip: qsTr("Fixtures without a dimmer (RGB only): the FX dims their colour from this level. Auto: like the dimmers of the FX, or full")
    // the speed slider: 0..1 -> 0..360 BPM, finer at the slow end
    function bpmToSlider(bpm) { return Math.sqrt(Math.max(0, Math.min(360, bpm)) / 360) }
    function sliderToBpm(v) { return Math.round(v * v * 360 * 10) / 10 }
    // (⅙: «Colour snap wave», a colour a beat)
    readonly property var multipliers: [0.125, 1 / 6, 0.25, 1 / 3, 0.5, 2 / 3, 1, 2, 3, 4, 8]
    // the list, with the multiplier of the FX when it is another one (a Move
    // FX converted: x0.4), so the combo shows what it goes at
    readonly property var multiplierList: {
        const m = controls.fx.multiplier || 1
        let list = multipliers.slice()
        if (!list.some(v => Math.abs(v - m) < 1e-6)) {
            list.push(m)
            list.sort((a, b) => a - b)
        }
        return list
    }
    // the timing chips (Shapes.chips)
    function chipName(key) {
        switch (key) {
        case "together": return qsTr("Together")
        case "wave": return qsTr("Wave")
        case "oddEven": return qsTr("Odd / even")
        case "threes": return qsTr("In threes")
        case "chase": return qsTr("Chase")
        case "random": return qsTr("Random")
        case "outsideIn": return qsTr("Outside in")
        case "insideOut": return qsTr("Inside out")
        case "backwards": return qsTr("Backwards")
        case "snapSoft": return qsTr("Snap / soft")
        }
        return ""
    }
    function chipTip(key) {
        switch (key) {
        case "together": return qsTr("All at the same time: no wave, no step, no grouping")
        case "wave": return qsTr("A wave over all of them: «Wave per X» on all, no grouping")
        case "oddEven": return qsTr("The odd and the even ones half a cycle apart: «Wave per X» 2")
        case "threes": return qsTr("One in every three together, in three parts: «Every X» 3 and a wave over them")
        case "chase": return qsTr("One after the other: «Step per X» on all")
        case "random": return qsTr("One after the other, in a random order")
        case "outsideIn": return qsTr("From the outside in: the ends first, the centre last (a wave, or a step if it had one)")
        case "insideOut": return qsTr("From the inside out: the centre first; the shape travels the other way")
        case "backwards": return qsTr("The other way round: the order reversed (with «Outside in», in and out swap)")
        case "snapSoft": return qsTr("Swaps a snap shape and its smooth twin: square and sine, pulse and bump")
        }
        return ""
    }
    // why a chip is off (Shapes.chipBlocked)
    function blockedTip(reason) {
        switch (reason) {
        case "partial": return qsTr("Off: it would change the shape, and not all the fixtures of this FX are selected")
        case "mixed": return qsTr("Off: it would change the shape, and the fixtures don't all have the same one")
        case "linked": return qsTr("Off: it would change the shape of this FX alone, and it is linked to others")
        case "noTwin": return qsTr("Off: this shape has no such other version")
        case "order": return qsTr("Off: a random order or «By number» can't be reversed")
        case "mixedTiming": return qsTr("Off: the selected fixtures are in FX with another grouping or order")
        }
        return ""
    }
    function multiplierText(m) {
        const fractions = [[0.125, "⅛"], [1 / 6, "⅙"], [0.25, "¼"], [1 / 3, "⅓"], [0.5, "½"], [2 / 3, "⅔"]]
        for (const f of fractions)
            if (Math.abs(f[0] - m) < 1e-6)
                return "×" + f[1]
        return Number.isInteger(m) ? "×" + m : "×" + Number(m).toLocaleString(Qt.locale(), "f", 2)
    }

    spacing: 8

    // (the Layout sizes go on the instances: a GridLayout ignores them in a component root)
    component Caption: Text {
        color: Theme.textDim
        font.pixelSize: Theme.fontSmall
        elide: Text.ElideRight
    }
    component Value: Text {
        color: Theme.text
        font.family: Theme.monoFamily
        font.pixelSize: Theme.fontSmall
        horizontalAlignment: Text.AlignRight
    }

    // ------------------------------------------------------------ FX
    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        // the shape (its name: fxshapes.js): click to pick another
        Rectangle {
            objectName: "shapeBox"
            Layout.preferredWidth: 92
            Layout.preferredHeight: 62
            radius: Theme.radiusSmall
            color: shapeMouse.containsMouse ? Theme.surfaceHover : Theme.background
            border.color: Theme.border
            FxShape {
                anchors { left: parent.left; right: parent.right; top: parent.top; bottom: shapeLabel.top; margins: 4 }
                figure: controls.panTilt
                value: controls.panTilt ? (controls.fx.figure || 0) : (controls.fx.mode || 1)
                rotate: controls.panTilt ? (controls.fx.rotate || 0) : 0
            }
            Text {
                id: shapeLabel
                objectName: "shapeName"
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 3 }
                horizontalAlignment: Text.AlignHCenter
                text: controls.mixed(controls.panTilt ? "figure" : "mode") ? qsTr("mixed")
                      : controls.panTilt ? Theme.fxFigureNames[controls.fx.figure || 0]
                      : shapePicker.shapeName((Shapes.axesOf(controls.fx.mode || 1) || {}).shape)
                color: Theme.textDim
                font.pixelSize: 10
                elide: Text.ElideRight
            }
            MouseArea {
                id: shapeMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                // (fixtures with different shapes, or no FX yet: the shape shown sends too)
                onClicked: shapePicker.openFor(controls.panTilt, controls.panTilt ? (controls.fx.figure || 0) : (controls.fx.mode || 1),
                                               !controls.panTilt && (controls.mixed("mode") || controls.fx.active === false))
            }
            ToolTip.visible: shapeMouse.containsMouse
            ToolTip.text: controls.panTilt ? qsTr("Figure: click to choose another")
                                           : qsTr("Shape: %1. Click to choose another").arg(controls.mixed("mode") ? qsTr("mixed") : shapePicker.describe(controls.fx.mode || 1))
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 3
            columnSpacing: 8
            rowSpacing: 2

            Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: controls.panTilt ? qsTr("Swing pan") : qsTr("Swing") }
            HSlider {
                Layout.minimumWidth: 60
                Layout.preferredWidth: 120
                Layout.fillWidth: true
                from: 0; to: 250; stepSize: 1
                resetValue: 50
                value: controls.fx.swing || 0
                onMoved: controls.edit({ swing: Math.round(value) })
            }
            Value { Layout.preferredWidth: 62; Layout.minimumWidth: 62; text: controls.mixed("swing") ? qsTr("mixed") : (controls.fx.swing || 0) + "%" }

            Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; visible: controls.panTilt; text: qsTr("Swing tilt") }
            HSlider {
                visible: controls.panTilt
                Layout.minimumWidth: 60
                Layout.preferredWidth: 120
                Layout.fillWidth: true
                from: 0; to: 250; stepSize: 1
                resetValue: 50
                value: controls.fx.swingTilt || 0
                onMoved: controls.edit({ swingTilt: Math.round(value) })
            }
            Value {
                Layout.preferredWidth: 62
                Layout.minimumWidth: 62
                visible: controls.panTilt
                text: controls.mixed("swingTilt") ? qsTr("mixed") : (controls.fx.swingTilt || 0) + "%"
            }

            Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: qsTr("Speed") }
            HSlider {
                Layout.minimumWidth: 60
                Layout.preferredWidth: 120
                Layout.fillWidth: true
                enabled: !controls.fx.syncBpm
                from: 0; to: 1
                resetValue: controls.bpmToSlider(30)
                value: controls.bpmToSlider(controls.fx.bpm || 0)
                onMoved: controls.edit({ bpm: controls.sliderToBpm(value) })
            }
            Value {
                objectName: "fxSpeed"
                Layout.preferredWidth: 62
                Layout.minimumWidth: 62
                readonly property real bpm: Math.round((controls.fx.bpm || 0) * 10) / 10
                text: controls.mixed("bpm") ? qsTr("mixed")
                      : controls.fx.syncBpm ? (controls.tappedBpm > 0 ? Math.round(controls.tappedBpm) + " BPM" : qsTr("show"))
                      : bpm === 0 ? qsTr("stop") : (bpm < 100 ? bpm.toLocaleString(Qt.locale(), "f", bpm % 1 === 0 ? 0 : 1) : Math.round(bpm)) + " BPM"
                MouseArea {
                    anchors.fill: parent
                    enabled: !controls.fx.syncBpm
                    hoverEnabled: true
                    ToolTip.text: qsTr("%1 BPM: double click to type it").arg(parent.bpm.toLocaleString(Qt.locale(), "f", parent.bpm % 1 === 0 ? 0 : 1))
                    ToolTip.visible: containsMouse
                    ToolTip.delay: 700
                    onDoubleClicked: {
                        promptLoader.active = true
                        promptLoader.item.ask(qsTr("Speed (0 to 360 BPM)"), String(parent.bpm), (text) => {
                            const bpm = Theme.parseNumber(text, -1)
                            if (bpm >= 0)
                                controls.edit({ bpm: Math.min(360, bpm) })
                        })
                    }
                }
                Loader { id: promptLoader; active: false; sourceComponent: Component { TextPrompt {} } }
            }

            // the fixtures without a dimmer: the level their colour is dimmed from
            Caption {
                Layout.preferredWidth: 92
                Layout.minimumWidth: 92
                visible: controls.virtualDimmer
                text: qsTr("Virtual dimmer")
            }
            HSlider {
                visible: controls.virtualDimmer
                Layout.minimumWidth: 60
                Layout.preferredWidth: 120
                Layout.fillWidth: true
                from: 0; to: 100; stepSize: 1
                resetValue: 100
                value: Math.round((controls.fx.virtualLevel === undefined ? 255 : controls.fx.virtualLevel) * 100 / 255)
                onMoved: controls.edit({ virtualBase: Math.round(value * 255 / 100) })
                ToolTip.text: controls.virtualTip; ToolTip.visible: hovered
            }
            AppButton {
                visible: controls.virtualDimmer
                Layout.preferredWidth: 62
                Layout.minimumWidth: 62
                implicitHeight: 24
                checkable: true
                checked: (controls.fx.virtualBase === undefined ? -1 : controls.fx.virtualBase) < 0
                text: checked ? qsTr("Auto") : Math.round((controls.fx.virtualLevel || 0) * 100 / 255) + " %"
                ToolTip.text: controls.virtualTip; ToolTip.visible: hovered
                onClicked: controls.edit({ virtualBase: checked ? -1 : (controls.fx.virtualLevel || 0) })
            }
        }
    }

    Flow {
        Layout.fillWidth: true
        spacing: 6

        AppButton {
            text: "½"
            implicitHeight: 28
            enabled: !controls.fx.syncBpm
            ToolTip.text: qsTr("Half the speed"); ToolTip.visible: hovered
            // (bpmScale: on each FX of a selection over several, from its own speed)
            onClicked: controls.edit({ bpm: Math.max(0.5, (controls.fx.bpm || 0) / 2), bpmScale: 0.5 })
        }
        AppButton {
            text: "×2"
            implicitHeight: 28
            enabled: !controls.fx.syncBpm
            ToolTip.text: qsTr("Twice the speed"); ToolTip.visible: hovered
            onClicked: controls.edit({ bpm: Math.min(360, Math.max(1, (controls.fx.bpm || 0) * 2)), bpmScale: 2 })
        }
        AppButton {
            text: qsTr("BPM of the show")
            implicitHeight: 28
            checkable: true
            // (some of the FX on it, some not: half lit)
            partial: controls.mixed("syncBpm")
            checked: !!controls.fx.syncBpm && !partial
            ToolTip.text: qsTr("The speed and the beat follow the show (tap, BPM fader or dial), or the rhythm tapped on the button of its scene"); ToolTip.visible: hovered
            onClicked: controls.edit({ syncBpm: checked })
        }
        Text { text: qsTr("Multiplier"); color: Theme.textDim; font.pixelSize: Theme.fontSmall; height: 28; verticalAlignment: Text.AlignVCenter }
        ComboBox {
            // (wide enough for a value of its own: ×0,17)
            implicitWidth: 96
            implicitHeight: 28
            model: controls.multiplierList.map(m => controls.multiplierText(m))
            currentIndex: controls.multiplierList.findIndex(v => Math.abs(v - (controls.fx.multiplier || 1)) < 1e-6)
            displayText: controls.mixed("multiplier") ? qsTr("mixed") : currentText
            onActivated: (i) => controls.edit({ multiplier: controls.multiplierList[i] })
        }
    }
    // a rhythm of its own: it doesn't go on the beat of the show
    Text {
        Layout.fillWidth: true
        visible: !!controls.fx.syncBpm && controls.tappedBpm > 0
        text: qsTr("Its own rhythm, tapped on its button (%1 BPM): not on the beat of the show").arg(Math.round(controls.tappedBpm))
        color: Theme.warning
        font.pixelSize: Theme.fontSmall
        wrapMode: Text.WordWrap
    }

    // ------------------------------------------------------------ pan/tilt
    Flow {
        Layout.fillWidth: true
        visible: controls.panTilt
        spacing: 6
        // (some of the selection with it, some without: half lit, and a click turns it on)
        AppButton {
            text: qsTr("Invert pan")
            implicitHeight: 28
            checkable: true
            partial: controls.mixed("panInvert")
            checked: !!controls.fx.panInvert && !partial
            ToolTip.text: controls.mixedTip; ToolTip.visible: hovered && partial
            onClicked: controls.edit({ panInvert: checked })
        }
        AppButton {
            text: qsTr("Invert tilt")
            implicitHeight: 28
            checkable: true
            partial: controls.mixed("tiltInvert")
            checked: !!controls.fx.tiltInvert && !partial
            ToolTip.text: controls.mixedTip; ToolTip.visible: hovered && partial
            onClicked: controls.edit({ tiltInvert: checked })
        }
        AppButton {
            text: qsTr("Backwards")
            implicitHeight: 28
            checkable: true
            partial: controls.mixed("reverse")
            checked: !!controls.fx.reverse && !partial
            ToolTip.text: controls.mixedTip; ToolTip.visible: hovered && partial
            onClicked: controls.edit({ reverse: checked })
        }
    }
    RowLayout {
        Layout.fillWidth: true
        visible: controls.panTilt
        spacing: 8
        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: qsTr("Rotate") }
        HSlider {
            Layout.minimumWidth: 60
            Layout.preferredWidth: 120
            Layout.fillWidth: true
            from: 0; to: 359; stepSize: 1
            value: controls.fx.rotate || 0
            onMoved: controls.edit({ rotate: Math.round(value) })
        }
        Value { Layout.preferredWidth: 62; Layout.minimumWidth: 62; text: controls.mixed("rotate") ? qsTr("mixed") : (controls.fx.rotate || 0) + "°" }
    }

    // ------------------------------------------------------------ FX timing
    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }
    Text {
        Layout.fillWidth: true
        text: controls.partial ? qsTr("FX timing: for the whole FX (except the phase)") : qsTr("FX timing")
        color: Theme.textDim
        font.pixelSize: Theme.fontSmall
        font.weight: Font.DemiBold
        elide: Text.ElideRight
    }
    // one click fills the timing fields below (and, for some, the
    // direction or the snap of the shape: fxshapes.js); nothing changes
    // until a click. Lit: what the FX already is
    Flow {
        objectName: "timingChips"
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: Shapes.chips
            delegate: Item {
                id: chip
                required property string modelData
                readonly property var changes: Shapes.chipChanges(modelData, controls.fx)
                // (off: why, in its tip)
                readonly property string blocked: Shapes.chipBlocked(modelData, controls.fx)
                visible: Shapes.chipShown(modelData, controls.fx)
                implicitWidth: chipButton.implicitWidth
                implicitHeight: chipButton.implicitHeight
                width: implicitWidth
                height: implicitHeight
                AppButton {
                    id: chipButton
                    objectName: "chip_" + chip.modelData
                    anchors.fill: parent
                    enabled: chip.changes !== null
                    highlighted: controls.fx.active !== false && Shapes.chipOn(chip.modelData, controls.fx)
                    text: controls.chipName(chip.modelData)
                    textSize: Theme.fontSmall
                    implicitHeight: 26
                    leftPadding: 8
                    rightPadding: 8
                    onClicked: if (chip.changes !== null) controls.edit(chip.changes)
                }
                // (on the item, not the button: disabled, it says why)
                HoverHandler { id: chipHover }
                ToolTip {
                    objectName: "chipTip_" + chip.modelData
                    visible: chipHover.hovered
                    text: controls.chipTip(chip.modelData) + (chip.blocked.length > 0 ? "\n" + controls.blockedTip(chip.blocked) : "")
                }
            }
        }
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: 8
        rowSpacing: 6

        component CountSpin: SpinBox {
            id: countSpin
            // (its own properties: an inline component does not see the ids of the file)
            property int sets: 1
            property bool mixed: false
            from: -1
            to: 64
            editable: false
            implicitWidth: 150
            implicitHeight: 30
            textFromValue: (v) => v === 0 ? qsTr("Off") : v < 0 ? qsTr("All (%1)").arg(sets) : v
            // its own text: the spin box would not redo it when only the sets change
            contentItem: Text {
                text: countSpin.mixed ? qsTr("mixed")
                      : countSpin.value === 0 ? qsTr("Off") : countSpin.value < 0 ? qsTr("All (%1)").arg(countSpin.sets) : countSpin.value
                color: Theme.text
                font: countSpin.font
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        // the FX by where each fixture hangs, instead of the wave, the step,
        // the grouping and the wait
        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: qsTr("On the plan") }
        ComboBox {
            objectName: "planBox"
            implicitContentWidthPolicy: ComboBox.WidestText
            Layout.preferredWidth: Math.max(170, implicitContentWidth + leftPadding + rightPadding)
            implicitHeight: 30
            model: [qsTr("Off"), qsTr("Side to side"), qsTr("From the centre"), qsTr("Around"), qsTr("Spiral")]
            currentIndex: controls.fx.plan || 0
            displayText: controls.mixed("plan") ? qsTr("mixed") : currentText
            onActivated: (i) => controls.edit({ plan: i })
            ToolTip.text: qsTr("The shape travels over the 2D plan, by where each fixture hangs. Wave, step, grouping and wait are off meanwhile")
            ToolTip.visible: hovered
        }
        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; visible: repeatSpin.visible; text: controls.plan > 2 ? qsTr("Arms") : qsTr("Repeats") }
        CountSpin {
            id: repeatSpin
            objectName: "planRepeat"
            visible: controls.plan > 0 && !(controls.fx.planBounce && controls.plan < 3)
            from: 1; to: 8
            mixed: controls.mixed("planRepeat")
            value: controls.fx.planRepeat || 1
            onValueModified: controls.edit({ planRepeat: value })
            ToolTip.text: qsTr("How many go over the plan at once. The speed stays"); ToolTip.visible: hovered
        }
        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; visible: controls.plan > 0; text: qsTr("Width") }
        RowLayout {
            objectName: "planWidth"
            visible: controls.plan > 0
            spacing: 4
            HSlider {
                Layout.preferredWidth: 110
                from: 5; to: 100; stepSize: 1
                resetValue: 100
                value: controls.fx.planWidth || 100
                onMoved: controls.edit({ planWidth: Math.round(value) })
                ToolTip.text: qsTr("How much of the plan the shape takes; the rest waits at the base"); ToolTip.visible: hovered
            }
            Value { Layout.preferredWidth: 62; Layout.minimumWidth: 62; text: controls.mixed("planWidth") ? qsTr("mixed") : (controls.fx.planWidth || 100) + "%" }
        }
        Item { visible: bounceButton.visible; implicitWidth: 1; implicitHeight: 1 }
        AppButton {
            id: bounceButton
            objectName: "planBounce"
            visible: controls.plan === 1 || controls.plan === 2
            text: qsTr("There and back")
            implicitHeight: 28
            checkable: true
            partial: controls.mixed("planBounce")
            checked: !!controls.fx.planBounce && !partial
            onClicked: controls.edit({ planBounce: checked })
        }
        // by how high each one hangs, not by how far back
        Item { visible: controls.plan > 0; implicitWidth: 1; implicitHeight: 1 }
        AppButton {
            objectName: "planFront"
            visible: controls.plan > 0
            text: qsTr("From the front")
            implicitHeight: 28
            checkable: true
            partial: controls.mixed("planFront")
            checked: !!controls.fx.planFront && !partial
            onClicked: controls.edit({ planFront: checked })
            ToolTip.text: qsTr("Over the plan seen from the front: by how high each fixture hangs, not by how far back"); ToolTip.visible: hovered
        }
        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; visible: controls.plan === 1; text: qsTr("Direction") }
        RowLayout {
            objectName: "planAngle"
            visible: controls.plan === 1
            spacing: 4
            HSlider {
                Layout.preferredWidth: 110
                from: 0; to: 359; stepSize: 1
                resetValue: 0
                value: controls.fx.planAngle || 0
                onMoved: controls.edit({ planAngle: Math.round(value) })
                ToolTip.text: controls.fx.planFront ? qsTr("0°: from left to right. 90°: from the top down")
                                                    : qsTr("0°: from left to right. 90°: from the back towards the audience")
                ToolTip.visible: hovered
            }
            Value { Layout.preferredWidth: 62; Layout.minimumWidth: 62; text: controls.mixed("planAngle") ? qsTr("mixed") : (controls.fx.planAngle || 0) + "°" }
        }

        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: qsTr("Wave per X") }
        CountSpin {
            objectName: "fxWave"
            enabled: controls.plan === 0
            sets: controls.sets
            mixed: controls.mixed("wave")
            value: controls.fx.wave || 0
            onValueModified: controls.edit({ wave: value, step: value !== 0 ? 0 : (controls.fx.step || 0) })
            ToolTip.text: qsTr("The shape spreads over X fixtures (or sets): each one a bit later"); ToolTip.visible: hovered
        }
        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: qsTr("Step per X") }
        CountSpin {
            objectName: "fxStep"
            enabled: controls.plan === 0
            sets: controls.sets
            mixed: controls.mixed("step")
            value: controls.fx.step || 0
            onValueModified: controls.edit({ step: value, wave: value !== 0 ? 0 : (controls.fx.wave || 0) })
            ToolTip.text: qsTr("One fixture (or set) after the other, X of them"); ToolTip.visible: hovered
        }

        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: qsTr("Grouping") }
        RowLayout {
            objectName: "fxGrouping"
            enabled: controls.plan === 0
            spacing: 4
            // («Outside in» is saved as «mirror»: it pairs the ends, it inverts
            // nothing. Wide enough for its longest entry in every language)
            ComboBox {
                id: groupingBox
                implicitContentWidthPolicy: ComboBox.WidestText
                Layout.preferredWidth: Math.max(170, implicitContentWidth + leftPadding + rightPadding)
                implicitHeight: 30
                model: [qsTr("Off"), qsTr("Every X"), qsTr("Blocks of X"), qsTr("Divide by X"), qsTr("Outside in"), qsTr("By group")]
                currentIndex: controls.fx.grouping || 0
                displayText: controls.mixed("grouping") ? qsTr("mixed") : currentText
                onActivated: (i) => controls.edit({ grouping: i })
                ToolTip.text: (controls.fx.grouping || 0) === 4 ? qsTr("From the outside in: the first and the last fixture are one set, then the second and the one before the last… It inverts nothing")
                            : (controls.fx.grouping || 0) === 5 ? qsTr("The groups of the Patch that split the fixtures of the FX without overlapping, not a group that has them all. «Per fixture» shows the group of each one")
                            : ""
                ToolTip.visible: hovered && ToolTip.text.length > 0
            }
            SpinBox {
                id: groupSizeSpin
                visible: (controls.fx.grouping || 0) >= 1 && (controls.fx.grouping || 0) <= 4
                from: 1; to: 32
                implicitWidth: 96
                implicitHeight: 30
                value: controls.fx.groupSize || 2
                // («mixed» over its number: the spin box does not redo its text)
                Binding { target: groupSizeSpin.contentItem; property: "color"; value: "transparent"; when: controls.mixed("groupSize") }
                Text {
                    parent: groupSizeSpin.contentItem
                    anchors.fill: parent
                    visible: controls.mixed("groupSize")
                    text: qsTr("mixed")
                    font: groupSizeSpin.font
                    color: Theme.text
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onValueModified: controls.edit({ groupSize: value })
                ToolTip.text: qsTr("Fixtures in each set, half from each end: with 2, the first goes with the last")
                ToolTip.visible: hovered && (controls.fx.grouping || 0) === 4
            }
        }
        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: qsTr("Order") }
        RowLayout {
            spacing: 4
            // (with a pattern, the way it goes: a list of its own, one whose
            // entries change forgets where it was)
            ComboBox {
                objectName: "planOrder"
                visible: controls.plan > 0
                implicitWidth: 130
                implicitHeight: 30
                model: [qsTr("Selection"), qsTr("Reversed")]
                currentIndex: controls.fx.order || 0
                displayText: controls.mixed("order") ? qsTr("mixed") : currentText
                onActivated: (i) => controls.edit({ order: i })
            }
            ComboBox {
                objectName: "fxOrder"
                visible: controls.plan === 0
                implicitContentWidthPolicy: ComboBox.WidestText
                implicitHeight: 30
                model: [qsTr("Selection"), qsTr("Reversed"), qsTr("Random"), qsTr("By number"), qsTr("Random, apart")]
                currentIndex: controls.fx.order || 0
                displayText: controls.mixed("order") ? qsTr("mixed") : currentText
                onActivated: (i) => controls.edit({ order: i })
                ToolTip.text: qsTr("With «Step per X», a random order that keeps two neighbours of the 2D plan from lighting at once, or one right after the other, while there is room")
                ToolTip.visible: hovered && currentIndex === 4
            }
            AppButton {
                objectName: "otherOrder"
                visible: (controls.fx.order || 0) === 2 || (controls.fx.order || 0) === 4
                iconGlyph: Theme.iconRefresh
                implicitHeight: 30
                ToolTip.text: qsTr("Another random order"); ToolTip.visible: hovered
                onClicked: controls.edit({ seed: (controls.fx.seed || 1) + 1 })
            }
        }

        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: qsTr("Wait") }
        TimeSpin {
            objectName: "fxWait"
            enabled: controls.plan === 0
            implicitHeight: 30
            engineValue: controls.fx.wait || 0
            otherText: controls.mixed("wait") ? qsTr("mixed") : ""
            onEdited: (v) => controls.edit({ wait: v })
            ToolTip.text: qsTr("Time at the base after each run"); ToolTip.visible: hovered
        }
        Caption { Layout.preferredWidth: 92; Layout.minimumWidth: 92; text: qsTr("Phase") }
        RowLayout {
            spacing: 4
            HSlider {
                Layout.preferredWidth: 110
                from: 0; to: 359; stepSize: 1
                value: controls.fx.phase || 0
                onMoved: controls.edit({ phase: Math.round(value) })
            }
            Value { Layout.preferredWidth: 62; Layout.minimumWidth: 62; text: controls.mixed("phase") ? qsTr("mixed") : (controls.fx.phase || 0) + "°" }
        }
    }

    FxShapePicker {
        id: shapePicker
        objectName: "shapePicker"
        onPicked: (v) => controls.edit(controls.panTilt ? { figure: v } : { mode: v })
    }
}
