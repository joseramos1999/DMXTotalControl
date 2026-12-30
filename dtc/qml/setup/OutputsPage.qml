/*
  DMX Total Control
  OutputsPage.qml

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

/** Universes and their outputs: DMX USB interfaces, Art-Net, sACN... */
Item {
    id: page

    property bool levelsView: false
    /** «Revisar» (Parte 2 · 6): the panel of the check of the setup (Main) */
    signal checkWanted()

    /** Parte 2 · 6 (window.showProblem): the universes $universes (0-based)
     *  of a problem in sight, the first one scrolled to, their rows
     *  flashing twice */
    property var flashUniverses: []
    property bool flashLit: false
    property int flashSteps: 0
    function reveal(universes) {
        levelsView = false
        flashUniverses = Array.from(universes || [])
        if (flashUniverses.length > 0)
            Qt.callLater(() => uniList.positionViewAtIndex(Math.min(...flashUniverses), ListView.Contain))
        flashSteps = 4
        flashLit = true
        flashTimer.restart()
    }
    Timer {
        id: flashTimer
        interval: 260
        repeat: true
        onTriggered: {
            page.flashSteps--
            page.flashLit = page.flashSteps > 0 && page.flashSteps % 2 === 0
            if (page.flashSteps <= 0) {
                stop()
                page.flashUniverses = []
            }
        }
    }
    /** Parte 2 · 5: what the health pilot says of a universe's output, on
     *  its row ($problem: Core.health.universeProblems' { level, text, key }) */
    function healthText(problem) {
        if (!problem)
            return ""
        const key = problem.key || ""
        if (key.startsWith("network.") || key === "report:network") {
            const ip = (key.match(/\d{1,3}(\.\d{1,3}){3}/) || (problem.text || "").match(/\d{1,3}(\.\d{1,3}){3}/) || [""])[0]
            return ip.length > 0 ? qsTr("The network %1 isn't there").arg(ip) : problem.text
        }
        if (key.startsWith("output.openFailed"))
            return qsTr("The interface doesn't open")
        if (key.startsWith("output.waiting") || key === "report:output")
            return qsTr("The interface isn't connected")
        return problem.text || ""
    }
    /** The outputs of this computer (read once: the plugins list its network
     *  cards each time) */
    readonly property var detected: Core.io.outputs
    /** The outputs the universe $universe doesn't use yet (its output $but
     *  may stay where it is) */
    function freeOutputs(universe, but) {
        const taken = Array.from(universe.outputs).filter((o, i) => i !== but && o.line >= 0).map(o => o.plugin + "|" + o.line)
        return Array.from(page.detected).filter(o => taken.indexOf(o.key) < 0)
    }
    /** Where a network output goes, in one line */
    function settingsText(out) {
        const parts = [(out.kind === "sacn" ? qsTr("sACN universe %1") : qsTr("Art-Net universe %1")).arg(out.settings.universe),
                       out.settings.address.length > 0 ? out.settings.address : qsTr("to everybody")]
        if (out.kind === "sacn")
            parts.push(qsTr("priority %1").arg(out.settings.priority))
        if (out.blindPreview)
            parts.push(qsTr("with Blind, what you program"))
        return parts.join(" · ")
    }
    /** What can come in (read once, as the outputs) */
    readonly property var sources: {
        Core.io.outputs
        return Core.dmxInputs.sources()
    }
    function inputOf(universe) {
        return Array.from(Core.dmxInputs.inputs).find(i => i.universe === universe) || null
    }
    /** The DMX that comes in for a universe, in one line */
    function inputText(input) {
        const parts = input.kind === "sacn" ? [qsTr("sACN universe %1").arg(input.number)]
                    : input.kind === "artnet" ? [qsTr("Art-Net universe %1").arg(input.number)] : []
        parts.push(input.rules ? qsTr("rules on %n fixture(s)", "", input.fixtures.length) : qsTr("the highest wins"))
        parts.push(input.state === "ok" ? qsTr("coming in")
                 : input.state === "lost" ? qsTr("it stopped coming in: its last values stay")
                 : input.state === "gone" ? qsTr("not connected")
                 : input.state === "busy" ? qsTr("in use: an interface that sends an output can't receive at the same time")
                 : input.state === "loop" ? qsTr("not mixed: this program sends that universe") : qsTr("nothing has come in yet"))
        return parts.join(" · ")
    }

    ColumnLayout {
        anchors { fill: parent; margins: 16 }
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            // the subtitle shortens: the buttons always fit
            Column {
                Layout.fillWidth: true
                Layout.minimumWidth: 120
                Layout.preferredWidth: 200
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: qsTr("Outputs")
                    color: Theme.text
                    font.pixelSize: Theme.fontTitle
                    font.weight: Font.Bold
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: qsTr("Connect each universe to a DMX interface: DMX USB, Art-Net, sACN and more.")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    HoverHandler { id: subtitleHover }
                    ToolTip.text: text
                    ToolTip.visible: truncated && subtitleHover.hovered
                    ToolTip.delay: 500
                }
            }
            AppButton { text: qsTr("Universes"); iconGlyph: Theme.iconPlug; highlighted: !page.levelsView; onClicked: page.levelsView = false }
            AppButton { text: qsTr("DMX levels"); iconGlyph: Theme.iconSliders; highlighted: page.levelsView; onClicked: page.levelsView = true }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 28; color: Theme.border }
            AppButton { text: qsTr("Rescan"); iconGlyph: Theme.iconRefresh; onClicked: Core.io.refresh() }
            // Parte 2 · 6: «Revisar», the check of the setup, with its count
            CheckButton { onClicked: page.checkWanted() }
            AppButton { text: qsTr("Remove universe"); enabled: Core.io.universes.length > 1; onClicked: removeConfirm.ask() }
            AppButton { text: qsTr("Add universe"); iconGlyph: Theme.iconPlus; primary: true; onClicked: Core.io.addUniverse() }
        }

        DmxMonitor {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.levelsView
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !page.levelsView
            spacing: 12

            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: qsTr("Universes")

                // the DMX that comes in, mixed in or not: all of it
                Item {
                    id: inputsOn
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 8 }
                    height: visible ? 40 : 0
                    visible: Core.dmxInputs.inputs.length > 0
                    RowLayout {
                        anchors { fill: parent; leftMargin: 6; bottomMargin: 6 }
                        spacing: 10
                        Text {
                            Layout.fillWidth: true
                            text: Core.dmxInputs.on ? qsTr("The DMX that comes in is mixed with the lights")
                                                    : qsTr("The DMX that comes in is out of the lights")
                            color: Theme.textDim
                            elide: Text.ElideRight
                        }
                        AppButton {
                            objectName: "dmxInputOn"
                            text: qsTr("DMX input")
                            iconGlyph: Theme.iconImport
                            highlighted: Core.dmxInputs.on
                            ToolTip.text: qsTr("Stop all takes it out of the lights")
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                            onClicked: Core.dmxInputs.on = !Core.dmxInputs.on
                            MapTarget { target: ({ target: "dmxInput" }) }
                        }
                    }
                }
                ListView {
                    id: uniList
                    objectName: "universeList"
                    anchors { fill: parent; margins: 8; topMargin: 8 + inputsOn.height }
                    clip: true
                    spacing: 6
                    ScrollBar.vertical: AppScrollBar {}
                    KeepPlace { keeps: uniList; rows: Core.io.universes.length }

                    delegate: Rectangle {
                        id: uniRow
                        required property int index
                        readonly property var modelData: Core.io.universes[index] || ({ index: index, name: "", outputs: [] })
                        /** Its outputs; without any, a row to choose the first */
                        readonly property var outputRows: modelData.outputs.length > 0 ? modelData.outputs : [{ plugin: "", line: -1 }]
                        /** It goes out: each output has a line, and not one the
                         *  show didn't ask for in place of its own (Parte 2 · 6:
                         *  never green then), and its line opens (w6fix: a busy
                         *  interface is a grave problem of the check, never green
                         *  either) */
                        readonly property bool goesOut: Array.from(outputRows).every(o => o.line >= 0 && o.open !== false)
                                                        && !modelData.missing && !health
                        /** The DMX that comes in for it, or null */
                        readonly property var input: page.inputOf(modelData.index)
                        /** (nothing more to choose: no button) */
                        readonly property bool canAddOutput: modelData.outputs.length > 0 && page.freeOutputs(modelData, -1).length > 0
                        readonly property bool canAddInput: !input && page.sources.length > 0
                        /** (Parte 2 · 6) A row of a problem of the check, flashing */
                        readonly property bool flashing: page.flashLit && page.flashUniverses.indexOf(modelData.index) >= 0
                        /** (Parte 2 · 5) What the health pilot says of its
                         *  output now (its interface, its network): red (amber
                         *  without fixtures), never green */
                        readonly property var health: Core.health.universeProblems[String(modelData.index)] || null
                        readonly property color healthTint: health && health.level === "error" ? Theme.danger : Theme.warning
                        width: uniList.width
                        height: Math.max(64, uniContent.implicitHeight + 14)
                        radius: Theme.radiusSmall
                        color: flashing ? Qt.alpha(Theme.warning, 0.28) : Theme.surfaceRaised
                        border.color: flashing ? Theme.warning : health ? healthTint : goesOut ? Qt.alpha(Theme.success, 0.5) : Theme.border
                        border.width: health && !flashing ? 2 : 1

                        RowLayout {
                            id: uniContent
                            anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
                            spacing: 14

                            Rectangle {
                                width: 40; height: 40; radius: 8
                                color: uniRow.goesOut ? Qt.alpha(Theme.success, 0.18) : Theme.background
                                Text {
                                    anchors.centerIn: parent
                                    text: uniRow.modelData.index + 1
                                    color: uniRow.goesOut ? Theme.success : Theme.textDim
                                    font.pixelSize: Theme.fontLarge
                                    font.weight: Font.Bold
                                }
                            }

                            ColumnLayout {
                                Layout.preferredWidth: 200
                                spacing: 0
                                TextField {
                                    id: uniName
                                    Layout.fillWidth: true
                                    text: uniRow.modelData.name
                                    color: Theme.text
                                    selectByMouse: true
                                    background: Rectangle { color: uniName.activeFocus ? Theme.background : "transparent"; radius: 4; border.color: uniName.activeFocus ? Theme.accent : "transparent" }
                                    onEditingFinished: { Core.io.setUniverseName(uniRow.modelData.index, text); focus = false }
                                }
                                // Parte 2 · 6: the output the show asked for and
                                // that isn't on this computer (its plugin isn't
                                // installed, or it fell back to another line)
                                Text {
                                    id: requestedText
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 6
                                    visible: (uniRow.modelData.requested || "").length > 0
                                    text: uniRow.modelData.requestedPluginMissing
                                          ? qsTr("The show: %1 (not installed here)").arg(uniRow.modelData.requested || "")
                                          : qsTr("The show: %1 (not here)").arg(uniRow.modelData.requested || "")
                                    color: Theme.readable(Theme.warning, Theme.surfaceRaised)
                                    font.pixelSize: Theme.fontSmall
                                    elide: Text.ElideRight
                                    HoverHandler { id: requestedHover }
                                    ToolTip.text: text
                                    ToolTip.visible: requestedHover.hovered && truncated
                                    ToolTip.delay: 500
                                }
                                // Parte 2 · 5: what the health pilot says of
                                // its output now («La red 192.168.1.10 no está»)
                                Text {
                                    id: healthLine
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 6
                                    visible: !!uniRow.health
                                    text: page.healthText(uniRow.health)
                                    color: Theme.readable(uniRow.healthTint, Theme.surfaceRaised)
                                    font.pixelSize: Theme.fontSmall
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                    HoverHandler { id: healthHover }
                                    ToolTip.text: text
                                    ToolTip.visible: healthHover.hovered && truncated
                                    ToolTip.delay: 500
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.topMargin: 7
                                Layout.bottomMargin: 7
                                spacing: 6

                                Repeater {
                                    model: uniRow.outputRows
                                    delegate: ColumnLayout {
                                        id: outRow
                                        required property var modelData
                                        required property int index
                                        readonly property bool goesOut: modelData.line >= 0 && !modelData.missing && modelData.open !== false
                                        /** It has a line and doesn't open (busy): said here
                                         *  of one among others (of the only one, with its health) */
                                        readonly property bool shut: modelData.line >= 0 && modelData.open === false && uniRow.outputRows.length > 1
                                        // (its interface unplugged: it waits for it, and goes back to it)
                                        readonly property var choices: [{ key: "", label: qsTr("Not connected") }].concat(
                                            modelData.waiting ? [{ key: "waiting", label: qsTr("Waiting for %1").arg(modelData.outputName) }] : [],
                                            page.freeOutputs(uniRow.modelData, index).map(o => ({ key: o.key, label: o.plugin + " — " + o.name })))
                                        Layout.fillWidth: true
                                        spacing: 0

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 8
                                            IconLabel { icon: Theme.iconPlug; color: outRow.goesOut && !uniRow.health ? Theme.success : Theme.textFaint }
                                            ComboBox {
                                                objectName: "output" + uniRow.modelData.index + "-" + outRow.index
                                                Layout.fillWidth: true
                                                textRole: "label"
                                                model: outRow.choices
                                                currentIndex: {
                                                    const key = outRow.modelData.waiting ? "waiting"
                                                              : outRow.modelData.line >= 0 ? outRow.modelData.plugin + "|" + outRow.modelData.line : ""
                                                    return Math.max(0, outRow.choices.findIndex(c => c.key === key))
                                                }
                                                onActivated: (i) => {
                                                    const key = outRow.choices[i].key
                                                    if (key === "waiting") {
                                                        return
                                                    } else if (key.length === 0) {
                                                        Core.io.clearOutput(uniRow.modelData.index, outRow.index)
                                                    } else {
                                                        const sep = key.lastIndexOf("|")
                                                        Core.io.setOutput(uniRow.modelData.index, key.substring(0, sep), parseInt(key.substring(sep + 1)), outRow.index)
                                                    }
                                                }
                                            }
                                            AppButton {
                                                objectName: "outputSettings" + uniRow.modelData.index + "-" + outRow.index
                                                visible: !!outRow.modelData.settings
                                                iconGlyph: Theme.iconGear
                                                flat: true
                                                Accessible.name: qsTr("Settings of this output")
                                                ToolTip.text: qsTr("Settings of this output")
                                                ToolTip.visible: hovered
                                                ToolTip.delay: 500
                                                onClicked: settingsDialog.openFor(uniRow.modelData.index, outRow.index)
                                            }
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            Layout.leftMargin: 30
                                            visible: text.length > 0
                                            text: outRow.shut ? qsTr("The interface doesn't open")
                                                : outRow.modelData.settings ? page.settingsText(outRow.modelData) : ""
                                            color: outRow.shut ? Theme.readable(Theme.danger, Theme.surfaceRaised) : Theme.textDim
                                            font.pixelSize: Theme.fontSmall
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                                RowLayout {
                                    visible: !!uniRow.input
                                    Layout.fillWidth: true
                                    spacing: 8
                                    readonly property bool bad: !!uniRow.input && uniRow.input.state !== "ok" && uniRow.input.state !== "waiting"
                                    IconLabel {
                                        icon: Theme.iconImport
                                        color: parent.bad ? Theme.warning : uniRow.input && uniRow.input.state === "ok" && Core.dmxInputs.on ? Theme.success : Theme.textFaint
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 0
                                        Text {
                                            Layout.fillWidth: true
                                            text: uniRow.input ? qsTr("DMX input: %1").arg(uniRow.input.plugin + " — " + uniRow.input.name) : ""
                                            color: Theme.text
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            objectName: "inputState" + uniRow.modelData.index
                                            Layout.fillWidth: true
                                            text: uniRow.input ? page.inputText(uniRow.input) : ""
                                            color: parent.parent.bad ? Theme.readable(Theme.warning, Theme.surfaceRaised) : Theme.textDim
                                            font.pixelSize: Theme.fontSmall
                                            elide: Text.ElideRight
                                            HoverHandler { id: inputHover }
                                            ToolTip.text: text
                                            ToolTip.visible: inputHover.hovered && truncated
                                            ToolTip.delay: 500
                                        }
                                    }
                                    AppButton {
                                        objectName: "inputSettings" + uniRow.modelData.index
                                        iconGlyph: Theme.iconGear
                                        flat: true
                                        Accessible.name: qsTr("Settings of this input")
                                        ToolTip.text: qsTr("Settings of this input")
                                        ToolTip.visible: hovered
                                        ToolTip.delay: 500
                                        onClicked: inputDialog.openFor(uniRow.modelData.index, uniRow.input, page.sources)
                                    }
                                }
                                RowLayout {
                                    visible: uniRow.canAddOutput || uniRow.canAddInput
                                    spacing: 8
                                    AppButton {
                                        objectName: "addOutput" + uniRow.modelData.index
                                        visible: uniRow.canAddOutput
                                        text: qsTr("Add output")
                                        iconGlyph: Theme.iconPlus
                                        flat: true
                                        implicitHeight: 26
                                        onClicked: addMenu.openFor(uniRow.modelData, this)
                                    }
                                    AppButton {
                                        objectName: "addInput" + uniRow.modelData.index
                                        visible: uniRow.canAddInput
                                        text: qsTr("Add input")
                                        iconGlyph: Theme.iconImport
                                        flat: true
                                        implicitHeight: 26
                                        ToolTip.text: qsTr("DMX of another desk or program, mixed with what goes out")
                                        ToolTip.visible: hovered
                                        ToolTip.delay: 500
                                        onClicked: inputDialog.openFor(uniRow.modelData.index, null, page.sources)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Panel {
                Layout.preferredWidth: 340
                Layout.fillHeight: true
                title: qsTr("Detected outputs")

                ListView {
                    id: outList
                    anchors { fill: parent; margins: 8 }
                    clip: true
                    spacing: 4
                    model: page.detected
                    ScrollBar.vertical: AppScrollBar {}
                    delegate: Column {
                        required property var modelData
                        width: outList.width
                        leftPadding: 6
                        bottomPadding: 6
                        Text {
                            width: parent.width - 12
                            text: modelData.name
                            color: Theme.text
                            elide: Text.ElideRight
                        }
                        Text {
                            text: modelData.plugin
                            color: Theme.textFaint
                            font.pixelSize: Theme.fontSmall
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 30
                        visible: outList.count === 0
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: qsTr("No outputs found. Plug in your DMX interface and press Rescan.")
                        color: Theme.textDim
                    }
                }
            }
        }
    }

    // one more output of a universe: the ones it doesn't use yet
    ActionMenu {
        id: addMenu
        property int universe: 0
        property int output: 0
        /** (read when it opens: choosing one changes them) */
        property var choices: []
        function openFor(row, button) {
            universe = row.index
            output = row.outputs.length
            choices = page.freeOutputs(row, -1)
            popupBelow(button)
        }
        Instantiator {
            model: addMenu.choices
            delegate: ActionMenuItem {
                required property var modelData
                objectName: "add " + modelData.key
                text: modelData.plugin + " — " + modelData.name
                glyph: Theme.iconPlug
                onTriggered: Core.io.setOutput(addMenu.universe, modelData.plugin, modelData.line, addMenu.output)
            }
            onObjectAdded: (index, object) => addMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => addMenu.removeItem(object)
        }
    }

    OutputSettingsDialog { id: settingsDialog }
    InputSettingsDialog { id: inputDialog }

    // Removing the last universe: not while fixtures are patched in it (they
    // would be left on a universe that doesn't exist), and asked first when it
    // is the input of a controller
    Popup {
        id: removeConfirm
        property int universe: -1
        property var use: ({})
        readonly property bool blocked: (use.fixtures || 0) > 0
        /** What goes with it */
        readonly property string goes: {
            const parts = []
            if ((use.devices || []).length > 0)
                parts.push(qsTr("It is the input of %1: that controller stops working until you enable it again in Mappings.").arg(use.devices.join(", ")))
            const input = page.inputOf(universe)
            if (input)
                parts.push(qsTr("Its DMX input (%1) goes with it.").arg(input.name))
            return parts.join(" ")
        }
        function ask() {
            universe = Core.io.universes.length - 1
            use = Core.io.universeUse(universe)
            // nothing in it: away at once
            if (!blocked && (use.devices || []).length === 0 && !page.inputOf(universe)) {
                Core.io.removeLastUniverse()
                return
            }
            open()
        }
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 440
        modal: true
        padding: 18
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
        contentItem: ColumnLayout {
            spacing: 12
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: removeConfirm.blocked ? qsTr("Universe %1 has fixtures").arg(removeConfirm.universe + 1)
                                            : qsTr("Remove universe %1?").arg(removeConfirm.universe + 1)
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: removeConfirm.blocked
                      ? qsTr("Fixtures patched in it: %1. Move them to another universe or delete them in Patch first.").arg(removeConfirm.use.fixtures)
                      : removeConfirm.goes
                color: Theme.textDim
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                AppButton { text: removeConfirm.blocked ? qsTr("OK") : qsTr("Cancel"); onClicked: removeConfirm.close() }
                AppButton {
                    visible: !removeConfirm.blocked
                    text: qsTr("Remove")
                    primary: true
                    accentColor: Theme.danger
                    onClicked: { Core.io.removeLastUniverse(); removeConfirm.close() }
                }
            }
        }
    }
}
