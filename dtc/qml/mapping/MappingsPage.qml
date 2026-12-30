/*
  DMX Total Control
  MappingsPage.qml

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
import QtQuick.Dialogs
import DMXTotalControl
import DMXTotalControl.Backend
import "../components/devicetoasts.js" as DeviceToasts

/**
 * External control (mappings): MIDI, OSC, DMX input and keyboard.
 * The mappings with their settings, the devices to listen to (and to light
 * up), and a monitor of the messages in and out.
 */
Item {
    id: page

    property string tab: "mappings"
    signal message(string text, bool isError)
    /** «Revisar» (Parte 2 · 6): the panel of the check of the setup (Main) */
    signal checkWanted()
    property int selectedId: -1

    /** Parte 2 · 6 (window.showProblem): the device $key in sight in
     *  Devices, its row flashing twice; a device that isn't there: the
     *  first of its mappings selected */
    property string flashDevice: ""
    property bool flashLit: false
    property int flashSteps: 0
    function revealDevice(key) {
        for (let i = 0; i < deviceRows.count; i++) {
            if (deviceRows.get(i).devKey === key) {
                tab = "devices"
                Qt.callLater(() => devices.positionViewAtIndex(i, ListView.Contain))
                flashDevice = key
                flashSteps = 4
                flashLit = true
                flashTimer.restart()
                return
            }
        }
        const first = Core.mapping.mappings.find(m => m.device === key)
        if (first)
            revealMapping(first.id)
        else
            tab = "devices"
    }
    /** Parte 2 · 5: what the health pilot says of the device $key now
     *  (Core.health.problems: gone, not opening, being opened again), or
     *  null; window.showProblem brings its row in sight (revealDevice) */
    function healthOf(key) {
        const found = Core.health.problems.find(p => p.target && p.target.device === key)
        return found !== undefined ? found : null
    }
    /** A mapping selected, in sight */
    function revealMapping(id) {
        tab = "mappings"
        selectedId = id
        showSelected()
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
                page.flashDevice = ""
            }
        }
    }
    readonly property var selected: { Core.mapping.revision; return selectedId >= 0 ? Core.mapping.mapping(selectedId) : ({}) }

    /* The lists keep their rows: a change updates them in place. (A list given
     * as the model was made again on every change and the view went back to
     * the top: a colour picked for a mapping down the list lost it.) */
    component PortBox: SpinBox {
        from: 1; to: 65535
        editable: true
        implicitWidth: 104
        implicitHeight: 28
        textFromValue: (value) => String(value)
        valueFromText: (text) => parseInt(text) || from
    }
    ListModel { id: mappingRows }
    ListModel { id: deviceRows }

    /** $model gets $rows, row by row in place */
    function fillRows(model, rows) {
        for (let i = 0; i < rows.length; i++) {
            if (i < model.count)
                model.set(i, rows[i])
            else
                model.append(rows[i])
        }
        if (model.count > rows.length)
            model.remove(rows.length, model.count - rows.length)
    }
    function readMappings() {
        const words = mappingSearch.text.toLowerCase().split(" ")
        const found = Core.mapping.mappings.filter(m => {
            const said = ((m.sourceText || "") + " " + (m.targetText || "")).toLowerCase()
            return words.every(w => said.includes(w))
        })
        fillRows(mappingRows, found.map(m => ({
            mid: m.id, button: !!m.button, sourceText: m.sourceText || "", targetText: m.targetText || "",
            // (a key mapping on Pause: it has the key, not the show stop)
            pauseKey: !!m.pauseKey,
            // (the colour of its LED, and whether it is that of a button of
            // the SHOW or of a playback)
            ledRgb: m.ledRgb || "", ledLinked: !!m.ledLinked,
            // (on a scene "toggle" is a press in the mode of the top bar, GO or
            // Stop; «Ir a una pestaña» and «Página del SHOW» go on the press,
            // whatever their mode)
            mode: ["appPage", "showPage", "showPageNext", "showPagePrevious", "bankGroups", "bankScenes", "sendOsc", "sendMidi"].indexOf(m.target) >= 0
                  || (m.mode === "toggle" && ["scene", "sceneIndex"].indexOf(m.target || "scene") >= 0)
                  ? "press" : (m.mode || "") })))
    }
    function readDevices() {
        fillRows(deviceRows, Core.mapping.devices.map(d => ({
            devKey: d.key, devName: d.name || "", plugin: d.plugin || "", kind: d.kind || "", inputOn: !!d.enabled,
            universe: d.universe, feedbackOn: !!d.feedback, canFeedback: !!d.canFeedback, clockOn: !!d.clock,
            controller: d.controller || "", group: d.group || "",
            // (Parte 2 · 4: an enabled device whose port isn't there, its
            // LEDs' port that isn't, a port there that doesn't open, the
            // port of another name it uses as its own)
            waiting: !!d.waiting, ledsWaiting: !!d.ledsWaiting, openFailed: !!d.openFailed,
            reason: d.reason || "", aliasPort: d.alias || "",
            inputPort: d.inputPort || 0, feedbackIP: d.feedbackIP || "", feedbackPort: d.feedbackPort || 0 })))
    }
    /** (Parte 2 · 4) What the row of a device says of its port, and in which
     *  colour: amber while it waits, red when it doesn't open */
    function portText(row) {
        if (row.waiting)
            return qsTr("Waiting for it to be connected")
        if (row.openFailed)
            return row.reason === "leds" ? qsTr("Its LEDs can't be opened: another program may be using them")
                                         : qsTr("Can't be opened: another program may be using it")
        if (row.ledsWaiting)
            return qsTr("LEDs: waiting for them to be connected")
        if (row.aliasPort.length > 0)
            return qsTr("Connected as «%1»").arg(row.aliasPort)
        return ""
    }
    function portTint(row) {
        return row.openFailed ? Theme.danger : Theme.warning
    }
    /** «Use another…» of the device $row (waiting: it came back with another
     *  name): the devices of its kind there and not in use, read now */
    function askReassign(row, button) {
        reassignMenu.deviceKey = row.devKey
        reassignMenu.candidates = Core.mapping.reassignCandidates(row.devKey)
        reassignMenu.popupBelow(button, true)
    }
    function rowOf(id) {
        for (let i = 0; i < mappingRows.count; i++) {
            if (mappingRows.get(i).mid === id)
                return i
        }
        return -1
    }
    /** The row $row of the list (the nearest there is) selected */
    function selectRow(row) {
        selectedId = mappingRows.count > 0 ? mappingRows.get(Math.max(0, Math.min(row, mappingRows.count - 1))).mid : -1
    }
    /** The selected mapping in view (added, duplicated) */
    function showSelected() {
        if (selectedId >= 0 && rowOf(selectedId) < 0)
            mappingSearch.clear()
        if (rowOf(selectedId) >= 0)
            list.positionViewAtIndex(rowOf(selectedId), ListView.Contain)
    }
    onSelectedIdChanged: showSelected()

    Connections {
        target: Core.mapping
        function onMappingsChanged() { page.readMappings() }
        function onDevicesChanged() { page.readDevices() }
    }
    Component.onCompleted: { readMappings(); readDevices() }

    function modeName(mode) {
        switch (mode) {
        case "toggle": return qsTr("Toggle")
        case "press": return qsTr("Press")
        case "flash": return qsTr("Flash")
        case "on": return qsTr("Only on")
        case "off": return qsTr("Only off")
        case "absolute": return qsTr("Absolute")
        case "incremental": return qsTr("Incremental")
        case "relative": return qsTr("Relative")
        case "relative2c": return qsTr("Relative (2's c.)")
        }
        return mode || ""
    }

    ColumnLayout {
        anchors { fill: parent; margins: 16 }
        spacing: 12

        // header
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
                    text: qsTr("Mappings")
                    color: Theme.text
                    font.pixelSize: Theme.fontTitle
                    font.weight: Font.Bold
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: qsTr("Drive the show from MIDI controllers, OSC, a DMX desk or the keyboard")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    HoverHandler { id: subtitleHover }
                    ToolTip.text: text
                    ToolTip.visible: truncated && subtitleHover.hovered
                    ToolTip.delay: 500
                }
            }
            Row {
                spacing: 0
                AppButton { text: qsTr("Mappings"); iconGlyph: Theme.iconList; highlighted: page.tab === "mappings"; onClicked: page.tab = "mappings" }
                AppButton { text: qsTr("Devices"); iconGlyph: Theme.iconPlug; highlighted: page.tab === "devices"; onClicked: page.tab = "devices" }
                AppButton { text: qsTr("Monitor"); iconGlyph: Theme.iconSearch; highlighted: page.tab === "monitor"; onClicked: page.tab = "monitor" }
            }
            // Parte 2 · 6: «Revisar», the check of the setup, with its count
            CheckButton { onClicked: page.checkWanted() }
            AppButton {
                text: Core.mapping.learnMode ? qsTr("Learning…") : qsTr("Learn")
                iconGlyph: Theme.iconTarget
                highlighted: Core.mapping.learnMode
                accentColor: Theme.learn
                ToolTip.text: qsTr("Pick a control of the app, then move the control of your device")
                ToolTip.visible: hovered
                onClicked: Core.mapping.learnMode = !Core.mapping.learnMode
            }
        }

        // ------------------------------------------------------------ mappings
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.tab === "mappings"
            spacing: 12

            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: qsTr("Mappings (%1)").arg(list.count)
                headerItems: [
                    TextField {
                        id: mappingSearch
                        objectName: "mappingSearch"
                        implicitWidth: 200
                        implicitHeight: 26
                        topPadding: 2
                        bottomPadding: 2
                        placeholderText: qsTr("Search…")
                        onTextChanged: page.readMappings()
                    },
                    AppButton {
                        text: qsTr("Add")
                        iconGlyph: Theme.iconPlus
                        implicitHeight: 26
                        onClicked: { commitEdits(); page.selectedId = Core.mapping.addMapping({ target: "scene" }) }
                    }
                ]

                ListView {
                    id: list
                    objectName: "mappingRows"
                    anchors { fill: parent; margins: 6 }
                    clip: true
                    spacing: 3
                    model: mappingRows
                    Keys.onUpPressed: page.selectRow(page.rowOf(page.selectedId) - 1)
                    Keys.onDownPressed: page.selectRow(page.rowOf(page.selectedId) + 1)
                    Keys.onDeletePressed: if (page.rowOf(page.selectedId) >= 0) editor.askRemove()
                    ScrollBar.vertical: AppScrollBar {}
                    delegate: Rectangle {
                        id: mappingRow
                        required property int mid
                        required property bool button
                        required property string sourceText
                        required property string targetText
                        required property string mode
                        required property bool pauseKey
                        required property string ledRgb
                        required property bool ledLinked
                        width: list.width
                        height: 46
                        radius: Theme.radiusSmall
                        color: page.selectedId === mid ? Qt.alpha(Theme.accent, 0.2)
                             : rowMouse.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised
                        border.color: page.selectedId === mid ? Theme.accent : "transparent"
                        MouseArea {
                            id: rowMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            // (what is being typed in the panel is of the one it
                            // leaves; the search may take that one off the list,
                            // and this row is another mapping then)
                            onClicked: {
                                const id = mappingRow.mid
                                list.forceActiveFocus()
                                page.selectedId = id
                            }
                        }
                        RowLayout {
                            anchors { fill: parent; leftMargin: 10; rightMargin: 10 }
                            spacing: 10
                            Rectangle {
                                width: 8; height: 8; radius: 4
                                color: mappingRow.button ? Theme.category("#ae3ec9") : Theme.accent
                            }
                            Text {
                                Layout.preferredWidth: parent.width * 0.42
                                text: mappingRow.sourceText
                                color: mappingRow.pauseKey ? Theme.readable(Theme.warning, Theme.surfaceRaised) : Theme.text
                                font.family: Theme.monoFamily
                                font.pixelSize: Theme.fontSmall
                                elide: Text.ElideRight
                            }
                            Text { text: "→"; color: Theme.textFaint }
                            Text {
                                Layout.fillWidth: true
                                text: mappingRow.targetText
                                color: Theme.text
                                elide: Text.ElideRight
                            }
                            Text {
                                text: page.modeName(mappingRow.mode)
                                color: Theme.textDim
                                font.pixelSize: Theme.fontSmall
                            }
                            // the colour of its LED (a colour pad), with a link
                            // when it is that of a button of the SHOW or a playback
                            Text {
                                visible: mappingRow.ledLinked && mappingRow.ledRgb.length > 0
                                text: Theme.iconLink
                                font.family: Theme.iconFamily
                                font.pixelSize: 9
                                color: Theme.textDim
                            }
                            Rectangle {
                                visible: mappingRow.ledRgb.length > 0
                                width: 12
                                height: 12
                                radius: 2
                                color: mappingRow.ledRgb.length > 0 ? mappingRow.ledRgb : "transparent"
                                opacity: Theme.lightLevel
                                border.color: Theme.borderStrong
                            }
                        }
                    }
                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 60
                        visible: list.count === 0 && mappingSearch.text.length === 0
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: qsTr("No mappings yet. Enable your devices, then press “Learn”, click a control of the app (a scene, a master, the mixer...) and move a control of your device.")
                        color: Theme.textDim
                    }
                    Text {
                        objectName: "mappingNothing"
                        anchors.centerIn: parent
                        width: parent.width - 60
                        visible: list.count === 0 && mappingSearch.text.length > 0
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: qsTr("No mapping matches “%1”").arg(mappingSearch.text)
                        color: Theme.textDim
                    }
                }
            }

            Panel {
                Layout.preferredWidth: 340
                Layout.fillHeight: true
                title: qsTr("Mapping")
                MappingEditor {
                    id: editor
                    anchors.fill: parent
                    mapping: page.selected
                    onRemoveWanted: (id) => {
                        const row = page.rowOf(id)
                        Core.mapping.removeMapping(id)
                        page.selectRow(row)
                    }
                    onDuplicated: (id) => page.selectedId = id
                }
            }
        }

        // ------------------------------------------------------------ devices
        Panel {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.tab === "devices"
            title: qsTr("Input devices")
            headerItems: [
                AppButton {
                    text: qsTr("Search again")
                    iconGlyph: Theme.iconRefresh
                    implicitHeight: 26
                    onClicked: Core.mapping.refreshDevices()
                }
            ]

            ListView {
                id: devices
                anchors { fill: parent; margins: 6 }
                clip: true
                spacing: 3
                model: deviceRows
                ScrollBar.vertical: AppScrollBar {}
                // the controllers and what is in use first; the DMX inputs
                // (a line for each network card) after
                section.property: "group"
                section.delegate: Text {
                    required property string section
                    width: devices.width
                    topPadding: 8
                    bottomPadding: 4
                    leftPadding: 4
                    text: section === "controllers" ? qsTr("Controllers and devices in use")
                                                    : qsTr("DMX inputs: interfaces and network")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.Bold
                    font.capitalization: Font.AllUppercase
                    elide: Text.ElideRight
                }
                delegate: Rectangle {
                    id: deviceRow
                    required property string devKey
                    required property string devName
                    required property string plugin
                    required property string kind
                    required property bool inputOn
                    required property int universe
                    required property bool feedbackOn
                    required property bool canFeedback
                    required property bool clockOn
                    required property string controller
                    required property bool waiting
                    required property bool ledsWaiting
                    required property bool openFailed
                    required property string reason
                    required property string aliasPort
                    required property int inputPort
                    required property string feedbackIP
                    required property int feedbackPort
                    // (OSC: where it listens and where its feedback goes)
                    readonly property bool portsShown: inputPort > 0
                    // (what the template asks about)
                    readonly property var device: ({ key: devKey, name: devName, enabled: inputOn })
                    // (Parte 2 · 5: what the health pilot says of it now)
                    // (w8fix: a controller back has its row as it is at once;
                    // the pilot's line of it, a second later, is not shown)
                    readonly property var health: DeviceToasts.rowHealth(page.healthOf(devKey),
                                                                         { kind: kind, waiting: waiting,
                                                                           ledsWaiting: ledsWaiting,
                                                                           openFailed: openFailed })
                    readonly property color healthTint: health && health.level === "error" ? Theme.danger : Theme.warning
                    // (Parte 2 · 4: what its port is doing, after its universe;
                    // the pilot's line only when it says something else)
                    readonly property string portText: page.portText(deviceRow)
                    readonly property bool healthLine: !!health && !waiting && !ledsWaiting && !openFailed
                    width: devices.width
                    height: (healthLine ? 62 : 48) + (portsShown ? 38 : 0)
                    radius: Theme.radiusSmall
                    // (Parte 2 · 6: the device of a problem of the check, flashing)
                    readonly property bool flashing: page.flashLit && page.flashDevice === devKey
                    color: flashing ? Qt.alpha(Theme.warning, 0.28) : Theme.surfaceRaised
                    border.color: flashing ? Theme.warning : health ? healthTint : "transparent"
                    RowLayout {
                        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 72; rightMargin: 12; bottomMargin: 8 }
                        visible: deviceRow.portsShown
                        spacing: 8
                        Text { text: qsTr("Listens on port"); color: Theme.textDim; font.pixelSize: Theme.fontSmall }
                        PortBox {
                            objectName: "oscInputPort"
                            value: deviceRow.inputPort
                            onValueModified: Core.mapping.setOscPorts(deviceRow.devKey, { inputPort: value })
                        }
                        Text { Layout.leftMargin: 12; text: qsTr("Feedback to"); color: Theme.textDim; font.pixelSize: Theme.fontSmall }
                        TextField {
                            objectName: "oscFeedbackIP"
                            Layout.preferredWidth: 130
                            implicitHeight: 28
                            color: Theme.text
                            text: deviceRow.feedbackIP
                            placeholderText: qsTr("IP address")
                            // (one that isn't valid: back to what it was)
                            onEditingFinished: {
                                if (text !== deviceRow.feedbackIP)
                                    Core.mapping.setOscPorts(deviceRow.devKey, { feedbackIP: text })
                                text = Qt.binding(() => deviceRow.feedbackIP)
                            }
                            ToolTip.text: qsTr("127.0.0.1 only reaches this computer: for another one, turn on the device with the address of your network card")
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                        }
                        Text { text: ":"; color: Theme.textDim }
                        PortBox {
                            objectName: "oscFeedbackPort"
                            value: deviceRow.feedbackPort
                            onValueModified: Core.mapping.setOscPorts(deviceRow.devKey, { feedbackPort: value })
                        }
                        Item { Layout.fillWidth: true }
                    }
                    RowLayout {
                        anchors { left: parent.left; right: parent.right; top: parent.top; leftMargin: 12; rightMargin: 12 }
                        height: deviceRow.healthLine ? 62 : 48
                        spacing: 12
                        Rectangle {
                            Layout.preferredWidth: 48
                            height: 22
                            radius: 4
                            color: Theme.category(deviceRow.kind === "midi" ? "#ae3ec9"
                                 : deviceRow.kind === "osc" ? "#17a2b8" : "#3d8bfd")
                            Text {
                                anchors.centerIn: parent
                                text: deviceRow.kind.toUpperCase()
                                color: Theme.textOn(parent.color)
                                font.pixelSize: 10
                                font.weight: Font.Bold
                            }
                        }
                        Column {
                            Layout.fillWidth: true
                            Text { text: deviceRow.devName; color: Theme.text; font.weight: Font.DemiBold }
                            // «MIDI · universe 1 · Waiting for it to be
                            // connected»: its port's state in its colour
                            RowLayout {
                                width: parent.width
                                spacing: 0
                                Text {
                                    text: deviceRow.plugin +
                                          (deviceRow.inputOn ? "  ·  " + qsTr("universe %1").arg(deviceRow.universe + 1) : "")
                                    color: Theme.textFaint
                                    font.pixelSize: Theme.fontSmall
                                }
                                Text {
                                    id: portLine
                                    Layout.fillWidth: true
                                    visible: deviceRow.portText.length > 0
                                    text: "  ·  " + deviceRow.portText
                                    // (amber while it waits, red when it doesn't
                                    // open; the port it uses as its own, dim)
                                    readonly property bool marked: deviceRow.waiting || deviceRow.ledsWaiting || deviceRow.openFailed
                                    color: marked ? Theme.readable(page.portTint(deviceRow), Theme.surfaceRaised) : Theme.textDim
                                    font.pixelSize: Theme.fontSmall
                                    font.weight: marked ? Font.DemiBold : Font.Normal
                                    elide: Text.ElideRight
                                    HoverHandler { id: portHover }
                                    ToolTip.text: deviceRow.portText
                                    ToolTip.visible: portHover.hovered && portLine.truncated
                                    ToolTip.delay: 500
                                }
                            }
                            Text {
                                width: parent.width
                                visible: deviceRow.healthLine
                                text: deviceRow.health ? deviceRow.health.text : ""
                                color: Theme.readable(deviceRow.healthTint, Theme.surfaceRaised)
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                        }
                        // Parte 2 · 4 (D4): a controller that waits, back with
                        // another name: its universe and its mappings go to a
                        // device there and not in use
                        AppButton {
                            id: reassignButton
                            // (or of a MIDI device that isn't a known controller: the
                            // same pad by Bluetooth, to its USB port that lights it)
                            visible: deviceRow.waiting ||
                                     (deviceRow.kind === "midi" && deviceRow.inputOn && deviceRow.controller.length === 0)
                            text: qsTr("Use another…")
                            iconGlyph: Theme.iconPlug
                            implicitHeight: 30
                            ToolTip.text: qsTr("If it came back with another name, or you connect it another way (by USB instead of Bluetooth): its universe and all its mappings go to the device you choose")
                            ToolTip.visible: hovered && !reassignMenu.visible
                            ToolTip.delay: 500
                            onClicked: page.askReassign(deviceRow, reassignButton)
                        }
                        // a known controller back in its mode, with all its
                        // LEDs again (Parte 2 · 4: done by itself when it is
                        // plugged in again; not while it or its LEDs wait,
                        // nor when it doesn't open)
                        AppButton {
                            visible: deviceRow.kind === "midi" && deviceRow.controller.length > 0 &&
                                     deviceRow.inputOn && deviceRow.feedbackOn &&
                                     !deviceRow.waiting && !deviceRow.ledsWaiting && !deviceRow.openFailed
                            text: qsTr("Get ready")
                            iconGlyph: Theme.iconRefresh
                            implicitHeight: 30
                            ToolTip.text: qsTr("Puts the controller in the mode its mappings use and sends all its LEDs again. When it is plugged in again this is done by itself; use it if its LEDs are not right or after changing its mode.")
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                            onClicked: {
                                Core.mapping.refreshController(deviceRow.devKey)
                                page.message(qsTr("%1 is ready").arg(deviceRow.devName), false)
                            }
                        }
                        // a whole controller in one go (not while it waits)
                        AppButton {
                            id: mapAllButton
                            visible: deviceRow.kind === "midi" && !deviceRow.waiting
                            text: qsTr("Map it all")
                            iconGlyph: Theme.iconWand
                            implicitHeight: 30
                            highlighted: deviceRow.controller.length > 0
                            ToolTip.text: qsTr("A whole controller in one go: the groups or the playbacks, on an Akai APC mini, APC mini mk2 or APC40 mkII, or the groups on an SMC-PAD")
                            // (not under the menu it opens below it)
                            ToolTip.visible: hovered && !templateMenu.visible
                            ToolTip.delay: 500
                            onClicked: templateMenu.popupBelow(mapAllButton)
                            // a controller and what it plays (the glyph of the
                            // groups or of the playbacks); the model of this
                            // device, when its name says it, marked
                            ActionMenu {
                                id: templateMenu
                                ActionMenuItem {
                                    text: qsTr("Akai APC mini → Groups")
                                    glyph: Theme.iconLayers
                                    hint: deviceRow.controller === "apcmini" ? qsTr("Detected") : ""
                                    hintColor: Theme.readable(Theme.accent)
                                    onTriggered: templateConfirm.ask(deviceRow.device, "apcmini", "groups")
                                }
                                ActionMenuItem {
                                    text: qsTr("Akai APC mini → Playbacks")
                                    glyph: Theme.iconStepForward
                                    hint: deviceRow.controller === "apcmini" ? qsTr("Detected") : ""
                                    hintColor: Theme.readable(Theme.accent)
                                    onTriggered: templateConfirm.ask(deviceRow.device, "apcmini", "playbacks")
                                }
                                MenuSection {}
                                ActionMenuItem {
                                    text: qsTr("Akai APC mini mk2 → Groups")
                                    glyph: Theme.iconLayers
                                    hint: deviceRow.controller === "apcmini2" ? qsTr("Detected") : ""
                                    hintColor: Theme.readable(Theme.accent)
                                    onTriggered: templateConfirm.ask(deviceRow.device, "apcmini2", "groups")
                                }
                                ActionMenuItem {
                                    text: qsTr("Akai APC mini mk2 → Playbacks")
                                    glyph: Theme.iconStepForward
                                    hint: deviceRow.controller === "apcmini2" ? qsTr("Detected") : ""
                                    hintColor: Theme.readable(Theme.accent)
                                    onTriggered: templateConfirm.ask(deviceRow.device, "apcmini2", "playbacks")
                                }
                                MenuSection {}
                                ActionMenuItem {
                                    text: qsTr("Akai APC40 mkII → Playbacks")
                                    glyph: Theme.iconStepForward
                                    hint: deviceRow.controller === "apc40mk2" ? qsTr("Detected") : ""
                                    hintColor: Theme.readable(Theme.accent)
                                    onTriggered: templateConfirm.ask(deviceRow.device, "apc40mk2", "playbacks")
                                }
                                MenuSection {}
                                ActionMenuItem {
                                    text: qsTr("SMC-PAD → Groups")
                                    glyph: Theme.iconLayers
                                    hint: deviceRow.controller === "smcpad" ? qsTr("Detected") : ""
                                    hintColor: Theme.readable(Theme.accent)
                                    onTriggered: templateConfirm.ask(deviceRow.device, "smcpad", "groups")
                                }
                                // one of the user: any controller
                                MenuSection {}
                                ActionMenuItem {
                                    text: qsTr("With a template of mine…")
                                    glyph: Theme.iconImport
                                    onTriggered: templateOpen.ask(deviceRow.device)
                                }
                                ActionMenuItem {
                                    text: qsTr("Save its mappings as a template…")
                                    glyph: Theme.iconSaveAs
                                    onTriggered: templateSave.ask(deviceRow.device)
                                }
                                // (the colours of the SHOW) its pads take the
                                // colours of the buttons of the SHOW they do
                                MenuSection { shown: deviceRow.controller.length > 0 }
                                ActionMenuItem {
                                    shown: deviceRow.controller.length > 0
                                    text: qsTr("Take the colours of the SHOW")
                                    glyph: Theme.iconPalette
                                    onTriggered: coloursConfirm.ask(deviceRow.device)
                                }
                            }
                        }
                        Text { text: qsTr("Input"); color: Theme.textDim }
                        AppSwitch {
                            checked: deviceRow.inputOn
                            // (the row stays: back to what the device is, if it could not change)
                            onToggled: { Core.mapping.setDeviceEnabled(deviceRow.devKey, checked); checked = Qt.binding(() => deviceRow.inputOn) }
                        }
                        Text { text: qsTr("Feedback (LEDs)"); color: Theme.textDim; visible: deviceRow.canFeedback }
                        AppSwitch {
                            visible: deviceRow.canFeedback
                            enabled: deviceRow.inputOn
                            checked: deviceRow.feedbackOn
                            onToggled: { Core.mapping.setDeviceFeedback(deviceRow.devKey, checked); checked = Qt.binding(() => deviceRow.feedbackOn) }
                        }
                        // (a virtual port to another program: no known controller follows a clock)
                        Text { text: qsTr("Send the tempo"); color: Theme.textDim; visible: clockSwitch.visible }
                        AppSwitch {
                            id: clockSwitch
                            objectName: "clockSwitch"
                            visible: deviceRow.kind === "midi" && deviceRow.canFeedback && deviceRow.controller.length === 0
                            enabled: deviceRow.inputOn && deviceRow.feedbackOn
                            checked: deviceRow.clockOn
                            onToggled: { Core.mapping.setDeviceClock(deviceRow.devKey, checked); checked = Qt.binding(() => deviceRow.clockOn) }
                            ToolTip.text: qsTr("The BPM of the show as a MIDI clock, for the video program or any other that follows one. Its feedback has to be on")
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                        }
                    }
                }
                Text {
                    anchors.centerIn: parent
                    width: parent.width - 60
                    visible: devices.count === 0
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("No input devices found. Connect a MIDI controller (or a DMX interface with an input): it appears by itself (if it doesn't, press “Search again”).")
                    color: Theme.textDim
                }
            }
        }

        MusicBands {
            Layout.fillWidth: true
            Layout.preferredHeight: 236
            visible: page.tab === "devices"
        }

        // ------------------------------------------------------------ monitor
        // (barra de pestañas · ola 5: the same monitor as the page «Monitor»;
        // it reads only while this tab is on screen and the window not
        // minimised: its own default)
        InputMonitor {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.tab === "monitor"
            title: qsTr("Messages in and out")
        }
    }

    // Parte 2 · 4 (D4) «Use another…» of a controller that waits: the devices
    // of its kind there and not in use; one chosen takes its universe (input
    // and LEDs) and all its mappings, and gets ready (the show changes)
    ActionMenu {
        id: reassignMenu
        property string deviceKey: ""
        property var candidates: []
        Instantiator {
            model: reassignMenu.candidates
            delegate: ActionMenuItem {
                required property var modelData
                text: modelData.name
                glyph: Theme.iconPlug
                onTriggered: Core.mapping.reassignDevice(reassignMenu.deviceKey, modelData.key)
            }
            onObjectAdded: (index, object) => reassignMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => reassignMenu.removeItem(object)
        }
        ActionMenuItem {
            shown: reassignMenu.candidates.length === 0
            enabled: false
            text: qsTr("No other device connected")
            glyph: Theme.iconPlug
        }
    }

    // the templates of the user: the mappings of a controller in a file
    AppFileDialog {
        id: templateSave
        property var device: ({})
        function ask(device) {
            templateSave.device = device
            selectedFile = String(Core.dialogFolder("mappings")).replace(/\/$/, "") + "/"
                         + encodeURIComponent(device.name.replace(/[\\/:*?\x22<>|]/g, "_")) + ".dtcmap"
            start()
        }
        kind: "mappings"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "dtcmap"
        title: qsTr("Save its mappings as a template")
        nameFilters: [qsTr("Mapping templates (*.dtcmap)")]
        onAccepted: {
            const error = Core.mapping.saveTemplate(device.key, selectedFile)
            page.message(error || qsTr("Template saved: use it from “Map it all” in any show"), error.length > 0)
        }
    }
    AppFileDialog {
        id: templateOpen
        property var device: ({})
        function ask(device) {
            templateOpen.device = device
            start()
        }
        kind: "mappings"
        title: qsTr("Choose the mapping template")
        nameFilters: [qsTr("Mapping templates (*.dtcmap)")]
        onAccepted: {
            const info = Core.mapping.templateInfo(selectedFile)
            if (info.error)
                page.message(info.error, true)
            else
                templateConfirm.askFile(device, selectedFile, info)
        }
    }

    // mapping a whole controller replaces the mappings of that device
    Popup {
        id: templateConfirm
        property var device: ({})
        property string controller: ""
        property string layout: "groups"
        /** A template of the user ($layout «file»): its file and what it has */
        property url file
        property var info: ({})
        function askFile(device, file, info) {
            templateConfirm.file = file
            templateConfirm.info = info
            ask(device, "", "file")
        }
        function ask(device, controller, layout) {
            templateConfirm.device = device
            templateConfirm.controller = controller
            templateConfirm.layout = layout
            open()
        }
        readonly property string explanation: layout === "file"
            ? qsTr("The template “%1” has %n control(s). Each one goes to what has the same name in this show: its scene, its group, its palette or its page; what isn't here is left with nothing to do. The mappings of this device are replaced.", "", info.count || 0).arg(info.name || "")
            : controller === "smcpad"
            ? qsTr("Each column of pads plays the first 4 scenes of a group (green: playing, yellow: ready): the groups 1-4 with PAD BANK lit and 5-8 with it off, as the pad is when it is plugged in. The knobs are the masters of the groups. ◀ changes the bank of groups, ▶ the bank of scenes, play is BeatGO, stop is stop all and record is Shift: while held, the pads play the scenes 5-8, the knobs are the speeds of the groups, play is tap and stop is blackout. The mappings of this device are replaced.")
            : layout === "groups"
            ? qsTr("Each column of pads plays the scenes of a group (green: playing, yellow: ready), the faders are the masters of the groups and the last one the grand master. The buttons under the pads release the groups; the ones on the right are blackout, stop all, pause, tap, BeatGO, previous, next and flash. The mappings of this device are replaced.")
            : controller === "apc40mk2"
            ? qsTr("Each track is a playback 1-8 of the current playback page: its fader, GO on the track button, Pause/Back on S, Flash on the record arm, select and release, and its first 5 cues on the clips. The scene buttons go to pages 1-5, the bank buttons change the page and the group, Play and Record are GO and Back of the selected playback. The device knobs are the faders of the playbacks 9-16, the track knobs the masters of the first groups. The mappings of this device are replaced.")
            : qsTr("Each column is a playback 1-8 of the current playback page: its fader (it picks up the level), from the bottom GO, Pause/Back, Flash and its first 5 cues (cue 1 at the top); the button under the pads releases it. The last fader is the grand master; the buttons on the right are previous and next page, GO and Back of the selected playback, blackout, tap, BeatGO and stop all. The mappings of this device are replaced.")
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 460
        modal: true
        padding: 18
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
        contentItem: ColumnLayout {
            spacing: 12
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: templateConfirm.layout === "file" ? qsTr("Map all of %1 with this template?").arg(templateConfirm.device.name || "")
                    : templateConfirm.layout === "groups" ? qsTr("Map all of %1 to the groups?").arg(templateConfirm.device.name || "")
                                                          : qsTr("Map all of %1 to the playbacks?").arg(templateConfirm.device.name || "")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: templateConfirm.explanation
                color: Theme.textDim
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                AppButton { text: qsTr("Cancel"); onClicked: templateConfirm.close() }
                AppButton {
                    text: qsTr("Map")
                    primary: true
                    onClicked: {
                        if (!templateConfirm.device.enabled)
                            Core.mapping.setDeviceEnabled(templateConfirm.device.key, true)
                        if (templateConfirm.layout === "file") {
                            const done = Core.mapping.applyTemplateFile(templateConfirm.device.key, templateConfirm.file)
                            page.message(done.error || qsTr("%n control(s) mapped", "", done.made)
                                         + (done.missing > 0 ? " · " + qsTr("%n thing(s) of the template not found in this show", "", done.missing) : ""),
                                         done.error.length > 0)
                        } else {
                            let n = Core.mapping.applyTemplate(templateConfirm.device.key, templateConfirm.controller, templateConfirm.layout)
                            page.message(qsTr("%n control(s) mapped", "", n), false)
                        }
                        templateConfirm.close()
                        page.tab = "mappings"
                    }
                }
            }
        }
    }

    // (the colours of the SHOW) «Take the colours of the SHOW» of a
    // controller: its pads light with the colour of the button of the SHOW
    // that does what they do (or of their playback), and follow it
    Popup {
        id: coloursConfirm
        property var device: ({})
        function ask(device) {
            coloursConfirm.device = device
            open()
        }
        /** What it did, in a message: how many pads took a colour, how many
         *  keep theirs (a colour the controller hasn't), how many have
         *  buttons of several colours (one is chosen in their mapping) */
        function tell(result) {
            const name = coloursConfirm.device.name || ""
            const noColour = result.noColour || 0
            let text = result.linked > 0 ? qsTr("%n pad(s) take the colours of the SHOW", "", result.linked)
                     : noColour > 0 ? ""
                     : result.already > 0 && result.ambiguous === 0 ? qsTr("The pads of %1 already take the colours of the SHOW").arg(name)
                     : result.ambiguous === 0 ? qsTr("No pad of %1 does what a button of the SHOW does").arg(name) : ""
            if (noColour > 0)
                text = (text.length > 0 ? text + ". " : "") +
                       qsTr("%n pad(s) keep their own colours: %1 doesn't have the colour of their button", "", noColour).arg(name)
            if (result.ambiguous > 0)
                text = (text.length > 0 ? text + ". " : "") +
                       qsTr("%n pad(s) do what buttons of several colours do: choose one in their mapping (“Find on the SHOW”)", "", result.ambiguous)
            page.message(text, false)
        }
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 460
        modal: true
        padding: 18
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
        contentItem: ColumnLayout {
            spacing: 12
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Take the colours of the SHOW for %1?").arg(coloursConfirm.device.name || "")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Each colour pad that does what a button of the SHOW does lights with the colour of that button and follows it when it changes. The buttons of a playback (GO, Pause/Back, Flash) take the colour of the playback. The pads of the safety and of Live health keep their own colours, and so do those that already take one.")
                color: Theme.textDim
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                AppButton { text: qsTr("Cancel"); onClicked: coloursConfirm.close() }
                AppButton {
                    text: qsTr("Take them")
                    primary: true
                    onClicked: {
                        coloursConfirm.tell(Core.mapping.takeShowColours(coloursConfirm.device.key))
                        coloursConfirm.close()
                        page.tab = "mappings"
                    }
                }
            }
        }
    }
}
