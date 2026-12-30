/*
  DMX Total Control
  MappingEditor.qml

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

/** One mapping: where it comes from, what it drives, how, and what it sends back */
Flickable {
    id: editor

    property var mapping: ({})
    readonly property int mid: mapping.id !== undefined ? mapping.id : -1
    readonly property bool button: Core.mapping.isButton(mapping.target || "scene")
    readonly property string source: mapping.source || "midi"
    readonly property var targetList: Core.mapping.targets()
    readonly property var targetInfo: targetList.find(t => t.target === mapping.target) || ({})
    readonly property bool learning: Core.mapping.pendingTarget.id !== undefined && Core.mapping.pendingTarget.id === mid

    // MIDI: the QLC+ channel holds the MIDI channel (top bits), CC 0-127 and notes 128-255
    readonly property int midiChannel: ((mapping.channel || 0) >> 12) + 1
    readonly property int midiCode: (mapping.channel || 0) & 0x0FFF
    readonly property bool midiNote: midiCode >= 128 && midiCode <= 255
    readonly property int midiNumber: midiNote ? midiCode - 128 : midiCode

    // the LEDs of the buttons
    readonly property bool ledsVisible: button && mapping.feedback !== false && (source === "midi" || source === "osc")
    readonly property var apcMiniColours: [
        { value: 0, color: "#20242c", name: qsTr("Off") },
        { value: 1, color: "#2fb344", name: qsTr("Green") },
        { value: 2, color: "#2fb344", name: qsTr("Green, blinking"), blink: true },
        { value: 3, color: "#e5484d", name: qsTr("Red") },
        { value: 4, color: "#e5484d", name: qsTr("Red, blinking"), blink: true },
        { value: 5, color: "#f5c524", name: qsTr("Yellow") },
        { value: 6, color: "#f5c524", name: qsTr("Yellow, blinking"), blink: true }
    ]
    readonly property var apcMini2Colours: [
        { value: 0, color: "#20242c", name: qsTr("Off") },
        { value: 3, color: "#ffffff", name: qsTr("White") },
        { value: 5, color: "#ff2020", name: qsTr("Red") },
        { value: 9, color: "#ff6a00", name: qsTr("Orange") },
        { value: 13, color: "#ffe600", name: qsTr("Yellow") },
        { value: 17, color: "#9dff00", name: qsTr("Lime") },
        { value: 21, color: "#00e040", name: qsTr("Green") },
        { value: 33, color: "#00ffaa", name: qsTr("Turquoise") },
        { value: 37, color: "#00d5ff", name: qsTr("Sky") },
        { value: 41, color: "#0088ff", name: qsTr("Ocean") },
        { value: 45, color: "#1f3dff", name: qsTr("Blue") },
        { value: 49, color: "#7a2bff", name: qsTr("Purple") },
        { value: 53, color: "#ff3df5", name: qsTr("Magenta") },
        { value: 57, color: "#ff2a8a", name: qsTr("Pink") }
    ]
    // the APC40 mkII has the same colours, and a dim blue for the cues that are there
    readonly property var apc40Colours: apcMini2Colours.slice(0, 11)
        .concat([{ value: 46, color: "#1a2a7a", name: qsTr("Dim blue") }]).concat(apcMini2Colours.slice(11))
    // the RGB pads (else buttons with one LED: on, blinking and off are numbers)
    readonly property bool rgbPad: Core.mapping.isRgbPad(mapping)
    // the pads of the APC mini mk2 and of the SMC-PAD: the same colours, lit in the same ways
    readonly property bool dimmedPads: ["apcmini2", "smcpad"].indexOf(mapping.controller) >= 0
    readonly property var ledPalette: mapping.controller === "apcmini" ? apcMiniColours
                                 : dimmedPads && rgbPad ? apcMini2Colours
                                 : mapping.controller === "apc40mk2" && rgbPad ? apc40Colours : []
    // how the RGB pads light (the MIDI channel of the state): the mk2 its brightness,
    // the APC40 mkII solid, or pulsing or blinking between the colour and dark
    readonly property var ledChannels: dimmedPads ? [1, 7, 10, 14] : [1, 10, 14]
    readonly property var ledChannelNames: dimmedPads
        ? [qsTr("Dim"), qsTr("Full"), qsTr("Pulsing"), qsTr("Blinking")]
        : [qsTr("Solid"), qsTr("Pulsing"), qsTr("Blinking")]
    // the scenes: their LED can have a colour of its own while they fade in or out
    readonly property bool fadeTarget: ["scene", "sceneIndex"].indexOf(mapping.target || "scene") >= 0
    /** (Parte 2 · 5) Its target, for the states of its LED: a string, so
     *  a change of a colour doesn't make the rows again under the click */
    readonly property string ledTarget: mapping.target || "scene"
    /** (the colours of the SHOW) its colours come from a button of the SHOW
     *  or a playback, and follow it: they are not picked here */
    readonly property bool colourLocked: ledColour.visible && ledColour.linked && !ledColour.link.broken && !ledColour.link.noColour

    // the playbacks: their pages (one more past the last, for a mapping made before the page)
    function pageChoices(follows, shown) {
        let names = Core.playbacks.pageNames.slice()
        for (let i = names.length; i <= shown; i++)
            names.push(qsTr("Page %1").arg(i + 1))
        return follows ? [qsTr("Current page (follows)")].concat(names) : names
    }
    readonly property bool functionPlayback: (targetInfo.needs === "playback" || targetInfo.needs === "playbackCue")
                                             && mapping.target !== "playbackSelect" && mapping.target !== "playbackFader"
                                             && mapping.target !== "playbackLiveTime"
    readonly property bool onFunction: functionPlayback && mapping.functionId !== undefined && mapping.functionId >= 0
    readonly property bool momentaryPlayback: button && (mapping.target || "").startsWith("playback") && mapping.target !== "playbackFlash"
    // (the show stop is held a second, whatever the mode; bringing back what
    // Stop all stopped, the fade to black, «Ir a una pestaña» and «Página del
    // SHOW» act on the press)
    readonly property bool held: ["showStop", "recoverStopped", "fadeToBlack", "sendOsc", "sendMidi", "appPage", "showPage", "showPageNext",
                                  "showPagePrevious", "shift", "bankGroups", "bankScenes"].indexOf(mapping.target) >= 0
    /** (Barra de pestañas · ola 3) «Página del SHOW»: that one, the next or
     *  the previous one */
    readonly property bool showPageTarget: ["showPage", "showPageNext", "showPagePrevious"].indexOf(mapping.target) >= 0
    /** The cue a "go to a cue" mapping plays now (the cuelist of its playback, or its own) */
    readonly property string cueNow: {
        if (targetInfo.needs !== "playbackCue")
            return ""
        Core.playbacks.revision
        const info = onFunction ? Core.playbacks.functionStatus(mapping.functionId)
                                : Core.playbacks.slotInfo(mapping.pbPage !== undefined ? mapping.pbPage : -1, mapping.slot || 0)
        if (!info.isCuelist)
            return info.empty === false ? qsTr("It is not a cuelist") : ""
        const cue = Core.cuelists.cues(info.functionId)[mapping.cue || 0]
        return cue ? qsTr("Now: cue %1 of %2").arg(cue.number + (cue.name ? " · " + cue.name : "")).arg(info.name)
                   : qsTr("%1 has no cue %2").arg(info.name).arg((mapping.cue || 0) + 1)
    }

    /** Deleting it, answered yes */
    signal removeWanted(int id)
    function askRemove() {
        const id = mid
        confirm.ask(qsTr("Delete this mapping?"), Core.mapping.describeSource(mapping) + " → " + Core.mapping.describeTarget(mapping),
                    qsTr("Delete"), () => removeWanted(id))
    }
    signal duplicated(int id)

    // the −/+ buttons of a SpinBox take 80 px: below this width its biggest value is cut ("100" shows "ı00")
    FontMetrics { id: spinFont; font.family: Theme.fontFamily; font.pixelSize: Theme.fontNormal }
    function spinMinWidth(spin) { return spin.leftPadding + spin.rightPadding + spinFont.advanceWidth(String(spin.to)) + 4 }

    function set(key, value) { let v = {}; v[key] = value; Core.mapping.updateMapping(mid, v) }
    function setMidi(note, number, channel) {
        set("channel", ((channel - 1) << 12) | (note ? 128 + number : number))
    }

    readonly property var functionList: Core.functions.slice().sort((a, b) => a.name.localeCompare(b.name))
    readonly property bool onSelectedScene: mapping.functionId === Core.mapping.selectedSceneId
    readonly property string selectedSceneName: {
        const scene = functionList.find(f => f.id === Core.zones.selectedScene)
        return scene ? scene.name : ""
    }
    // the selected scene on an absolute fader picks up: another scene selected doesn't jump to the fader
    function pickScene(id) {
        const pickup = id === Core.mapping.selectedSceneId && !button && (mapping.mode || "absolute") === "absolute"
        Core.mapping.updateMapping(mid, pickup ? { functionId: id, pickup: true } : { functionId: id })
    }
    function pickTarget(info) {
        // (a button becomes an absolute fader)
        const pickup = onSelectedScene && info.kind === "fader" && info.needs === "function"
                       && (button || mapping.mode === "absolute")
        Core.mapping.updateMapping(mid, pickup ? { target: info.target, pickup: true } : { target: info.target })
    }
    readonly property var zoneList: {
        let list = []
        for (let i = 0; i < Core.zones.count; i++)
            list.push({ id: Core.zones.zone(i).id, name: Core.zones.zone(i).name })
        return list
    }
    readonly property var deviceList: {
        // (Parte 2 · 4: an enabled device that waits for its port is said
        // not connected, as the absent ones)
        let list = [{ key: "", name: qsTr("Any device") }].concat(
            Core.mapping.devices.filter(d => d.kind === editor.source && d.enabled)
                .map(d => ({ key: d.key, name: d.waiting ? qsTr("%1 (not connected)").arg(d.name) : d.name })))
        // a device that isn't connected now keeps its mappings
        let key = mapping.device || ""
        if (key.length > 0 && list.findIndex(d => d.key === key) < 0)
            list.push({ key: key, name: qsTr("%1 (not connected)").arg(key.substring(key.indexOf("|") + 1)) })
        return list
    }

    contentHeight: column.implicitHeight + 24
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: AppScrollBar {}

    component Caption: Text {
        Layout.topMargin: 6
        color: Theme.textDim
        font.pixelSize: Theme.fontSmall
        font.weight: Font.DemiBold
    }
    component Section: Text {
        Layout.topMargin: 10
        color: Theme.text
        font.weight: Font.Bold
    }

    ColumnLayout {
        id: column
        x: 12
        y: 12
        width: editor.width - 24
        spacing: 4

        Text {
            visible: editor.mid < 0
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("Select a mapping, or add one")
            color: Theme.textFaint
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: editor.mid >= 0
            spacing: 4

            // ---------------------------------------------------------------- source
            Section { text: qsTr("Control") }
            ComboBox {
                Layout.fillWidth: true
                readonly property var kinds: ["midi", "osc", "dmx", "key", "audio"]
                model: ["MIDI", "OSC", qsTr("DMX input"), qsTr("Keyboard"), qsTr("The music")]
                currentIndex: Math.max(0, kinds.indexOf(editor.source))
                // (the music: its bass, whatever channel it had)
                onActivated: (i) => Core.mapping.updateMapping(editor.mid, kinds[i] === "audio"
                    ? { source: "audio", device: "", channel: 0, shift: false } : { source: kinds[i] })
            }
            ComboBox {
                objectName: "musicBand"
                Layout.fillWidth: true
                visible: editor.source === "audio"
                model: Core.music.bands.map(b => b.name)
                currentIndex: editor.source === "audio" ? editor.mapping.channel || 0 : 0
                onActivated: (i) => editor.set("channel", i)
            }
            Caption { visible: editor.source !== "key" && editor.source !== "audio"; text: qsTr("Device") }
            ComboBox {
                Layout.fillWidth: true
                visible: editor.source !== "key" && editor.source !== "audio"
                textRole: "name"
                model: editor.deviceList
                currentIndex: Math.max(0, editor.deviceList.findIndex(d => d.key === (editor.mapping.device || "")))
                onModelChanged: currentIndex = Qt.binding(() => Math.max(0, editor.deviceList.findIndex(d => d.key === (editor.mapping.device || ""))))
                onActivated: (i) => editor.set("device", editor.deviceList[i].key)
            }
            // CC / note and its number, the MIDI channel below (on one row "127" and "16" didn't fit)
            GridLayout {
                visible: editor.source === "midi"
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 6
                ComboBox {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 90
                    model: ["CC", qsTr("Note")]
                    currentIndex: editor.midiNote ? 1 : 0
                    onActivated: (i) => editor.setMidi(i === 1, editor.midiNumber, editor.midiChannel)
                }
                SpinBox {
                    id: midiNumberSpin
                    Layout.fillWidth: true
                    Layout.preferredWidth: 140
                    Layout.minimumWidth: editor.spinMinWidth(midiNumberSpin)
                    from: 0; to: 127; editable: true
                    value: editor.midiNumber
                    onValueModified: editor.setMidi(editor.midiNote, value, editor.midiChannel)
                }
                Text { text: qsTr("Channel"); color: Theme.textDim }
                SpinBox {
                    id: midiChannelSpin
                    Layout.fillWidth: true
                    Layout.preferredWidth: 140
                    Layout.minimumWidth: editor.spinMinWidth(midiChannelSpin)
                    from: 1; to: 16; editable: true
                    value: editor.midiChannel
                    onValueModified: editor.setMidi(editor.midiNote, editor.midiNumber, value)
                }
            }
            TextField {
                objectName: "mappingKey"
                Layout.fillWidth: true
                visible: editor.source === "osc" || editor.source === "key"
                color: Theme.text
                placeholderText: editor.source === "osc" ? "/scene/1" : qsTr("A key, e.g. Q or F9")
                text: editor.mapping.key || ""
                onEditingFinished: if (text !== (editor.mapping.key || "")) editor.set("key", editor.source === "key" ? text.toLowerCase() : text)
            }
            // Pause is the show stop's key (pressed twice): a mapping on it
            // (a show of before) takes it while it is there
            Text {
                Layout.fillWidth: true
                visible: editor.source === "key" && (editor.mapping.key || "").toLowerCase() === "pause"
                text: qsTr("While this mapping is on Pause, Pause does it and not the show stop (pressed twice). With another key, Pause is the show stop's again")
                color: Theme.readable(Theme.warning, Theme.surface)
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
            RowLayout {
                visible: editor.source === "dmx"
                Text { text: qsTr("Channel"); color: Theme.textDim }
                SpinBox {
                    from: 1; to: 512; editable: true
                    value: (editor.mapping.channel || 0) + 1
                    onValueModified: editor.set("channel", value - 1)
                }
            }
            AppButton {
                Layout.fillWidth: true
                text: editor.learning ? qsTr("Move a control of your device…") : qsTr("Learn the control")
                iconGlyph: Theme.iconTarget
                highlighted: editor.learning
                accentColor: Theme.learn
                onClicked: editor.learning ? Core.mapping.cancelLearn() : Core.mapping.learnSource(editor.mid)
            }
            // (bancos) what the control does while Shift is held
            RowLayout {
                visible: editor.mapping.target !== "shift" && editor.source !== "audio"
                Layout.fillWidth: true
                AppSwitch { checked: !!editor.mapping.shift; onToggled: editor.set("shift", checked) }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("With Shift held (the button mapped to “Shift”)")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }

            // ---------------------------------------------------------------- target
            Section { text: qsTr("Drives") }
            ComboBox {
                Layout.fillWidth: true
                textRole: "name"
                model: editor.targetList
                currentIndex: Math.max(0, editor.targetList.findIndex(t => t.target === editor.mapping.target))
                onActivated: (i) => editor.pickTarget(editor.targetList[i])
            }
            AppButton {
                id: sceneButton
                objectName: "mappingScene"
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "function"
                readonly property var scene: editor.functionList.find(f => f.id === editor.mapping.functionId)
                text: editor.onSelectedScene ? qsTr("The selected scene") : scene ? scene.name : qsTr("Choose a scene…")
                contentItem: CutText { text: sceneButton.text; color: Theme.text; verticalAlignment: Text.AlignVCenter }
                onClicked: sceneChoice.open()
            }
            Popup {
                id: sceneChoice
                parent: sceneButton
                y: sceneButton.height + 2
                width: sceneButton.width
                height: 440
                margins: 8
                padding: 8
                // (a list open: Esc closes it, nothing stops)
                modal: true
                dim: false
                focus: true
                background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
                function pick(id) {
                    close()
                    editor.pickScene(id)
                }
                onOpened: sceneBrowser.clearSearch()
                contentItem: ColumnLayout {
                    spacing: 6
                    // the one selected (the last pressed), whichever it is
                    AppButton {
                        Layout.fillWidth: true
                        text: qsTr("The selected scene")
                        highlighted: editor.onSelectedScene
                        onClicked: sceneChoice.pick(Core.mapping.selectedSceneId)
                    }
                    SceneBrowser {
                        id: sceneBrowser
                        objectName: "mappingSceneList"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        compact: true
                        currentId: editor.mapping.functionId !== undefined ? editor.mapping.functionId : -1
                        onSceneClicked: (id) => sceneChoice.pick(id)
                    }
                }
            }
            AppButton {
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "function"
                text: qsTr("FX macro on a group…")
                iconGlyph: Theme.iconPlus
                flat: true
                onClicked: fxMacroDialog.open()
            }
            FxMacroDialog { id: fxMacroDialog; onCreated: (id) => editor.pickScene(id) }
            // which scene the selected scene is now
            Text {
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "function" && editor.onSelectedScene
                text: editor.selectedSceneName.length > 0 ? qsTr("Now: %1").arg(editor.selectedSceneName)
                      : qsTr("No scene selected yet: press one in Live, in the SHOW or on your controller")
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
            readonly property var groupChoices: editor.targetInfo.needs === "zoneAll"
                ? [{ id: -1, name: qsTr("All groups") }].concat(editor.zoneList) : editor.zoneList
            ComboBox {
                Layout.fillWidth: true
                visible: ["zone", "zoneAll", "zoneIndex"].indexOf(editor.targetInfo.needs) >= 0
                textRole: "name"
                model: parent.groupChoices
                displayText: currentIndex < 0 ? qsTr("Choose a group…") : currentText
                currentIndex: parent.groupChoices.findIndex(z => z.id === editor.mapping.zoneId)
                onModelChanged: currentIndex = Qt.binding(() => parent.groupChoices.findIndex(z => z.id === editor.mapping.zoneId))
                onActivated: (i) => editor.set("zoneId", parent.groupChoices[i].id)
            }
            RowLayout {
                visible: editor.targetInfo.needs === "zoneIndex"
                Text { text: qsTr("Scene number"); color: Theme.textDim }
                SpinBox {
                    from: 1; to: 99; editable: true
                    value: (editor.mapping.index || 0) + 1
                    onValueModified: editor.set("index", value - 1)
                }
            }
            RowLayout {
                visible: ["zone", "zoneAll", "zoneIndex"].indexOf(editor.targetInfo.needs) >= 0 && editor.mapping.zoneId >= 0
                Layout.fillWidth: true
                AppSwitch { checked: !!editor.mapping.bank; onToggled: editor.set("bank", checked) }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Follows the banks: 8 groups or 8 scenes further on in each one")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }
            ComboBox {
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "mixer"
                textRole: "name"
                model: Core.mixer.mixers
                // (-2: its group was deleted, it drives nothing)
                currentIndex: Core.mixer.mixers.findIndex(m => m.id === (editor.mapping.mixerId !== undefined ? editor.mapping.mixerId : -1))
                onModelChanged: currentIndex = Qt.binding(() => Core.mixer.mixers.findIndex(m => m.id === (editor.mapping.mixerId !== undefined ? editor.mapping.mixerId : -1)))
                displayText: currentIndex < 0 ? qsTr("Choose a group…") : currentText
                onActivated: (i) => editor.set("mixerId", Core.mixer.mixers[i].id)
            }
            readonly property var paletteList: Core.palettes.palettes.map(p => ({
                id: p.id, name: p.code + " · " + p.name }))
            readonly property var paletteGroups: [{ id: -1, name: qsTr("Its own fixtures") }].concat(Core.patch.groups)
            ComboBox {
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "palette"
                textRole: "name"
                model: parent.paletteList
                displayText: currentIndex < 0 ? qsTr("Choose a palette…") : currentText
                currentIndex: parent.paletteList.findIndex(p => p.id === editor.mapping.paletteId)
                onModelChanged: currentIndex = Qt.binding(() => parent.paletteList.findIndex(p => p.id === editor.mapping.paletteId))
                onActivated: (i) => editor.set("paletteId", parent.paletteList[i].id)
            }
            ComboBox {
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "palette"
                textRole: "name"
                model: parent.paletteGroups
                currentIndex: parent.paletteGroups.findIndex(g => g.id === (editor.mapping.groupId !== undefined ? editor.mapping.groupId : -1))
                onModelChanged: currentIndex = Qt.binding(() => parent.paletteGroups.findIndex(g => g.id === (editor.mapping.groupId !== undefined ? editor.mapping.groupId : -1)))
                displayText: currentIndex < 0 ? qsTr("Choose a group…") : currentText
                onActivated: (i) => editor.set("groupId", parent.paletteGroups[i].id)
            }
            GridLayout {
                visible: editor.targetInfo.needs === "palette"
                columns: 2
                columnSpacing: 10
                Text { text: qsTr("Fade in"); color: Theme.textDim }
                TimeSpin {
                    implicitWidth: 150
                    to: 6000
                    engineValue: editor.mapping.fadeIn || 0
                    onEdited: (ms) => editor.set("fadeIn", ms)
                }
                Text { text: qsTr("Fade out"); color: Theme.textDim }
                TimeSpin {
                    implicitWidth: 150
                    to: 6000
                    engineValue: editor.mapping.fadeOut || 0
                    onEdited: (ms) => editor.set("fadeOut", ms)
                }
            }

            // a playback: its page (or the current one) and its number, or a cuelist wherever it is
            readonly property bool slotNeeded: editor.targetInfo.needs === "playback" || editor.targetInfo.needs === "playbackCue"
            readonly property int pbPage: editor.mapping.pbPage !== undefined ? editor.mapping.pbPage : -1
            ComboBox {
                Layout.fillWidth: true
                visible: parent.slotNeeded
                enabled: !editor.onFunction
                model: editor.pageChoices(true, parent.pbPage)
                currentIndex: parent.pbPage + 1
                onModelChanged: currentIndex = Qt.binding(() => parent.pbPage + 1)
                onActivated: (i) => editor.set("pbPage", i - 1)
            }
            RowLayout {
                visible: parent.slotNeeded
                enabled: !editor.onFunction
                Text { text: qsTr("Playback"); color: Theme.textDim }
                SpinBox {
                    from: 1; to: 20; editable: true
                    value: (editor.mapping.slot || 0) + 1
                    onValueModified: editor.set("slot", value - 1)
                }
            }
            Caption { visible: editor.functionPlayback; text: qsTr("Or a cuelist or a scene, wherever it is") }
            ComboBox {
                Layout.fillWidth: true
                visible: editor.functionPlayback
                readonly property var choices: [{ id: -1, name: qsTr("None: the playback above") }].concat(editor.functionList)
                textRole: "name"
                model: choices
                currentIndex: Math.max(0, choices.findIndex(f => f.id === (editor.mapping.functionId !== undefined ? editor.mapping.functionId : -1)))
                onModelChanged: currentIndex = Qt.binding(() => Math.max(0, choices.findIndex(f => f.id === (editor.mapping.functionId !== undefined ? editor.mapping.functionId : -1))))
                onActivated: (i) => editor.set("functionId", choices[i].id)
            }
            RowLayout {
                visible: editor.targetInfo.needs === "playbackCue"
                Text { text: qsTr("Cue (1 is the first one in the list)"); color: Theme.textDim }
                SpinBox {
                    from: 1; to: 999; editable: true
                    value: (editor.mapping.cue || 0) + 1
                    onValueModified: editor.set("cue", value - 1)
                }
            }
            Text {
                Layout.fillWidth: true
                visible: editor.cueNow.length > 0
                text: editor.cueNow
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
            // the fade to black: its time
            RowLayout {
                visible: editor.targetInfo.needs === "time"
                Text { text: qsTr("Time"); color: Theme.textDim }
                TimeSpin {
                    implicitWidth: 150
                    from: 1
                    to: 600
                    engineValue: editor.mapping.time !== undefined ? editor.mapping.time : Core.safety.defaultFadeToBlackMs
                    onEdited: (ms) => editor.set("time", ms)
                }
            }
            // playback page N
            ComboBox {
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "playbackPage"
                model: editor.pageChoices(false, Math.max(0, parent.pbPage))
                currentIndex: Math.max(0, parent.pbPage)
                onModelChanged: currentIndex = Qt.binding(() => Math.max(0, parent.pbPage))
                onActivated: (i) => editor.set("pbPage", i)
            }
            // (barra de pestañas · ola 2) «Ir a una pestaña»: which one (one of
            // a newer version stays, as it is)
            readonly property var tabChoices: editor.targetInfo.needs === "appPage"
                                              ? Core.mapping.pages(editor.mapping.pageId || "") : []
            ComboBox {
                objectName: "tabChoice"
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "appPage"
                textRole: "name"
                model: parent.tabChoices
                displayText: currentIndex < 0 ? qsTr("Choose a tab…") : currentText
                currentIndex: parent.tabChoices.findIndex(p => p.id === (editor.mapping.pageId || ""))
                onModelChanged: currentIndex = Qt.binding(() => parent.tabChoices.findIndex(p => p.id === (editor.mapping.pageId || "")))
                onActivated: (i) => editor.set("pageId", parent.tabChoices[i].id)
            }
            Text {
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "appPage"
                text: qsTr("It never asks for the password: a locked screen stays closed and a notice says so. It does nothing with the SHOW locked or a dialog open")
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
            // (ola 3) «Página del SHOW»: which one, by its ID (it follows the
            // page moved or renamed; a page deleted: «Elige una página…»)
            readonly property var showPageChoices: editor.targetInfo.needs === "showPage"
                                                   ? Core.surface.pages.map(p => ({ id: p.id, name: p.name })) : []
            ComboBox {
                objectName: "showPageChoice"
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "showPage"
                textRole: "name"
                model: parent.showPageChoices
                displayText: currentIndex < 0 ? qsTr("Choose a page…") : currentText
                currentIndex: parent.showPageChoices.findIndex(p => p.id === (editor.mapping.showPageId || ""))
                onModelChanged: currentIndex = Qt.binding(() => parent.showPageChoices.findIndex(p => p.id === (editor.mapping.showPageId || "")))
                onActivated: (i) => editor.set("showPageId", parent.showPageChoices[i].id)
            }
            Text {
                Layout.fillWidth: true
                visible: editor.showPageTarget
                text: qsTr("The SHOW comes on screen on that page, also locked (the kiosk). It does nothing with a dialog open; after the last page and before the first, nothing either")
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }

            MessageFields {
                Layout.fillWidth: true
                visible: editor.targetInfo.needs === "message"
                message: editor.mapping
                onEdited: (values) => { for (const key in values) editor.set(key, values[key]) }
            }

            // ---------------------------------------------------------------- mode
            // (the buttons of the playbacks act on the press, but Flash)
            Section { visible: !editor.momentaryPlayback && !editor.held; text: qsTr("Behaviour") }
            ComboBox {
                Layout.fillWidth: true
                visible: !editor.momentaryPlayback && !editor.held
                readonly property var modes: editor.button ? ["toggle", "flash", "on", "off"] : ["absolute", "incremental", "relative", "relative2c"]
                // (a scene: "toggle" is a press in the mode of the top bar)
                readonly property bool scene: ["scene", "sceneIndex"].indexOf(editor.mapping.target || "scene") >= 0
                model: editor.button
                       ? [scene ? qsTr("Press: follows GO / Stop") : qsTr("Toggle: each press on / off"), qsTr("Flash: while pressed"),
                          qsTr("Only on"), qsTr("Only off")]
                       : [qsTr("Absolute: follows the fader"), qsTr("Incremental: each press one step"), qsTr("Relative: endless encoder"),
                          qsTr("Relative: encoder, 1 up and 127 down")]
                currentIndex: Math.max(0, modes.indexOf(editor.mapping.mode))
                // the list changes between buttons and faders: pick the mode again
                onModelChanged: currentIndex = Qt.binding(() => Math.max(0, modes.indexOf(editor.mapping.mode)))
                onActivated: (i) => editor.set("mode", modes[i])
            }
            // the range on its own row: the labels of the switches (Loop, Step %) don't eat its width
            RowLayout {
                visible: !editor.button
                Layout.fillWidth: true
                spacing: 6
                Text { text: qsTr("From"); color: Theme.textDim }
                SpinBox {
                    id: minSpin
                    Layout.fillWidth: true
                    Layout.minimumWidth: editor.spinMinWidth(minSpin)
                    from: 0; to: 100; editable: true
                    value: editor.mapping.min !== undefined ? editor.mapping.min : 0
                    onValueModified: editor.set("min", value)
                }
                Text { text: qsTr("to"); color: Theme.textDim }
                SpinBox {
                    id: maxSpin
                    Layout.fillWidth: true
                    Layout.minimumWidth: editor.spinMinWidth(maxSpin)
                    from: 0; to: 100; editable: true
                    value: editor.mapping.max !== undefined ? editor.mapping.max : 100
                    onValueModified: editor.set("max", value)
                }
            }
            GridLayout {
                visible: !editor.button
                Layout.fillWidth: true
                columns: 4
                columnSpacing: 6
                Text { text: qsTr("Invert"); color: Theme.textDim }
                AppSwitch { checked: !!editor.mapping.invert; onToggled: editor.set("invert", checked) }
                Text { text: qsTr("Step %"); color: Theme.textDim; visible: editor.mapping.mode !== "absolute" }
                SpinBox {
                    id: stepSpin
                    Layout.fillWidth: true
                    Layout.minimumWidth: editor.spinMinWidth(stepSpin)
                    visible: editor.mapping.mode !== "absolute"
                    from: 1; to: 50; editable: true
                    value: editor.mapping.step || 5
                    onValueModified: editor.set("step", value)
                }
                Text { text: qsTr("Loop"); color: Theme.textDim; visible: editor.mapping.mode !== "absolute" }
                AppSwitch { visible: editor.mapping.mode !== "absolute"; checked: !!editor.mapping.loop; onToggled: editor.set("loop", checked) }
            }
            // a fader without a motor: it takes over where the level is (no jumps)
            RowLayout {
                visible: !editor.button && (editor.mapping.mode || "absolute") === "absolute"
                Layout.fillWidth: true
                AppSwitch { checked: !!editor.mapping.pickup; onToggled: editor.set("pickup", checked) }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Pick up the fader (no motor): it drives the level only after meeting it")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }

            // ---------------------------------------------------------------- feedback
            Section { text: qsTr("Feedback"); visible: editor.source === "midi" || editor.source === "osc" }
            RowLayout {
                visible: editor.source === "midi" || editor.source === "osc"
                AppSwitch { checked: editor.mapping.feedback !== false; onToggled: editor.set("feedback", checked) }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: editor.button ? qsTr("Light the button of the device") : qsTr("Move the motor fader of the device")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }
            // the LEDs: colours to pick on known controllers, numbers on the others
            RowLayout {
                Layout.fillWidth: true
                visible: editor.ledsVisible && editor.source === "midi"
                Text { text: qsTr("LEDs of"); color: Theme.textDim }
                ComboBox {
                    Layout.fillWidth: true
                    readonly property var kinds: ["", "apcmini", "apcmini2", "apc40mk2", "smcpad"]
                    model: [qsTr("Any controller (numbers)"), "Akai APC mini", "Akai APC mini mk2", "Akai APC40 mkII", "SMC-PAD"]
                    currentIndex: Math.max(0, kinds.indexOf(editor.mapping.controller || ""))
                    onActivated: (i) => editor.set("controller", kinds[i])
                }
            }
            // (the colours of the SHOW) a colour pad lights with the colour of
            // the button of the SHOW or of the playback it was learnt from,
            // and follows it; or with colours of its own
            ColumnLayout {
                id: ledColour
                // (read again with the mappings: an edit of the SHOW changes
                // them; a playback's with the playbacks too: another page shown,
                // renamed, another label, the same colour)
                readonly property var link: {
                    Core.mapping.revision
                    if (editor.mapping.ledFrom === "slot") {
                        Core.playbacks.revision
                        Core.playbacks.pageNames
                    }
                    return editor.mid >= 0 ? Core.mapping.ledLink(editor.mid) : ({})
                }
                readonly property bool linked: link.from === "button" || link.from === "slot"
                Layout.fillWidth: true
                visible: editor.ledsVisible && Core.mapping.colourPad(editor.mapping) && (linked || !!link.canLink || !!link.safety)
                spacing: 4
                RowLayout {
                    Layout.fillWidth: true
                    Text { text: qsTr("LED colour"); color: Theme.textDim }
                    // the colour it takes (as the SHOW shows it)
                    Rectangle {
                        visible: ledColour.linked && !ledColour.link.broken
                        width: 16
                        height: 16
                        radius: 3
                        color: ledColour.link.colour ? Theme.category(Theme.showColour(ledColour.link.colour)) : "transparent"
                        border.color: Theme.borderStrong
                    }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: ledColour.link.safety ? qsTr("Its own: the safety and Live health keep theirs")
                            : !ledColour.linked ? qsTr("Its own")
                            : ledColour.link.broken ? (ledColour.link.from === "slot" ? qsTr("Its playback is empty: it keeps its colours")
                                                                                      : qsTr("Its button is not on the SHOW: it keeps its colours"))
                            : ledColour.link.from === "slot" ? qsTr("Of the playback: %1 · %2").arg(ledColour.link.label).arg(ledColour.link.pageName)
                            : qsTr("Of the SHOW button: %1 · %2").arg(ledColour.link.label).arg(ledColour.link.pageName)
                        color: ledColour.link.broken ? Theme.readable(Theme.warning, Theme.surface) : Theme.text
                        font.pixelSize: Theme.fontSmall
                    }
                }
                Text {
                    Layout.fillWidth: true
                    visible: !!ledColour.link.noColour
                    wrapMode: Text.WordWrap
                    text: qsTr("The APC mini has no such colour: it keeps its own")
                    color: Theme.textFaint
                    font.pixelSize: Theme.fontSmall
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: !ledColour.link.safety
                    // «Buscar en el SHOW»: the buttons that do what it does
                    AppButton {
                        id: findButton
                        Layout.fillWidth: true
                        visible: !!ledColour.link.canLink && (!ledColour.linked || ledColour.link.from === "button")
                        implicitHeight: 28
                        text: qsTr("Find on the SHOW")
                        iconGlyph: Theme.iconSearch
                        onClicked: {
                            candidateMenu.candidates = Core.mapping.linkCandidates(editor.mid)
                            candidateMenu.popupBelow(findButton)
                        }
                    }
                    AppButton {
                        Layout.fillWidth: true
                        visible: ledColour.linked
                        implicitHeight: 28
                        text: qsTr("Own colours")
                        iconGlyph: Theme.iconPalette
                        onClicked: Core.mapping.unlinkLeds(editor.mid)
                    }
                }
                // off: its colour dim, or dark
                RowLayout {
                    Layout.fillWidth: true
                    visible: ledColour.linked && !ledColour.link.broken && !ledColour.link.noColour && !!ledColour.link.hasDim
                    Text { Layout.preferredWidth: Math.max(70, implicitWidth); text: qsTr("Off"); color: Theme.textDim }
                    ComboBox {
                        Layout.fillWidth: true
                        model: [qsTr("Its colour, dim"), qsTr("Dark")]
                        currentIndex: ledColour.link.dimOff ? 0 : 1
                        onActivated: (i) => Core.mapping.setLedOffDim(editor.mid, i === 0)
                    }
                }
                ActionMenu {
                    id: candidateMenu
                    property var candidates: []
                    Instantiator {
                        model: candidateMenu.candidates
                        delegate: ActionMenuItem {
                            required property var modelData
                            text: [modelData.pageName, modelData.sectionTitle, modelData.label].filter(t => !!t).join(" · ")
                            glyph: Theme.iconCircle
                            glyphColor: Theme.category(Theme.showColour(modelData.colour))
                            onTriggered: Core.mapping.linkLeds(editor.mid, modelData.section, modelData.cell)
                        }
                        onObjectAdded: (index, object) => candidateMenu.insertItem(index, object)
                        onObjectRemoved: (index, object) => candidateMenu.removeItem(object)
                    }
                    ActionMenuItem {
                        shown: candidateMenu.candidates.length === 0
                        enabled: false
                        text: qsTr("No button of the SHOW does this")
                        glyph: Theme.iconSearch
                    }
                }
            }
            Repeater {
                // (the states of its target, with their names: Parte 2 · 5,
                // the health pad has four of its own, the fourth always with
                // its colour; a scene's fades only when switched on)
                model: editor.ledsVisible ? Core.mapping.ledStates(editor.ledTarget) : []
                delegate: ColumnLayout {
                    id: ledRow
                    required property var modelData
                    // its colour (w5pad: «Error visto» of the health pad without its own, that of «Error nuevo»)
                    readonly property int current: Core.mapping.ledValue(editor.mapping, modelData.key)
                    readonly property int channel: editor.mapping[modelData.key + "Channel"] || 0
                    // what it lights with: its own channel, else the default of the state (APC mini mk2: on full, off dim,
                    // fading pulsing; the health pad: «Error nuevo» blinking, «Error visto» solid)
                    readonly property int shownChannel: channel !== 0 ? channel : (Core.mapping.defaultLedChannel(editor.mapping, modelData.key) || 1)
                    // the fades have a colour only when it is switched on (else on, then off)
                    readonly property bool fade: !!modelData.optional
                    readonly property bool own: !fade || (editor.mapping.fadeValue !== undefined && editor.mapping.fadeValue >= 0)
                    Layout.fillWidth: true
                    spacing: 3
                    RowLayout {
                        Layout.fillWidth: true
                        visible: ledRow.fade
                        // (a longer name in some languages: the switch moves along)
                        Text { Layout.preferredWidth: Math.max(70, implicitWidth); text: ledRow.modelData.name; color: Theme.textDim }
                        AppSwitch {
                            checked: ledRow.own
                            // (on: the colour of "on" to start with, in the default way of the fades)
                            onToggled: Core.mapping.updateMapping(editor.mid, checked
                                ? { fadeValue: editor.mapping.onValue || (editor.rgbPad ? 21 : 127), fadeChannel: 0 }
                                : { fadeValue: -1 })
                        }
                        Text {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: qsTr("Own colour while fading")
                            color: Theme.textDim
                            font.pixelSize: Theme.fontSmall
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        visible: !ledRow.own
                        wrapMode: Text.WordWrap
                        text: qsTr("Without it, the fade in shows the On colour and the fade out the Off colour")
                        color: Theme.textFaint
                        font.pixelSize: Theme.fontSmall
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        // (the fades: their number or how they light, under the switch)
                        visible: ledRow.own && (!ledRow.fade || editor.ledPalette.length === 0 || editor.rgbPad)
                        Text { Layout.preferredWidth: 70; text: ledRow.fade ? "" : ledRow.modelData.name; color: Theme.textDim }
                        // numbers: any controller
                        SpinBox {
                            visible: editor.ledPalette.length === 0
                            from: 0; to: 127; editable: true
                            value: ledRow.current
                            onValueModified: editor.set(ledRow.modelData.key + "Value", value)
                        }
                        // the RGB pads (APC mini mk2, APC40 mkII): how they light
                        ComboBox {
                            Layout.fillWidth: true
                            visible: editor.rgbPad
                            model: editor.ledChannelNames
                            currentIndex: Math.max(0, editor.ledChannels.indexOf(ledRow.shownChannel))
                            onModelChanged: currentIndex = Qt.binding(() => Math.max(0, editor.ledChannels.indexOf(ledRow.shownChannel)))
                            onActivated: (i) => editor.set(ledRow.modelData.key + "Channel", editor.ledChannels[i])
                        }
                        Item { Layout.fillWidth: true; visible: !editor.rgbPad }
                    }
                    Flow {
                        Layout.fillWidth: true
                        // (the colour of a button of the SHOW or of a playback: not picked here)
                        visible: editor.ledPalette.length > 0 && ledRow.own && !editor.colourLocked
                        spacing: 4
                        Repeater {
                            model: editor.ledPalette
                            delegate: Rectangle {
                                required property var modelData
                                width: 26
                                height: 26
                                radius: 4
                                color: modelData.color
                                opacity: Theme.lightLevel
                                border.color: ledRow.current === modelData.value ? Theme.text : Theme.border
                                border.width: ledRow.current === modelData.value ? 3 : 1
                                // a blinking colour
                                Text {
                                    anchors.centerIn: parent
                                    visible: !!modelData.blink
                                    text: "~"
                                    color: "black"
                                    font.weight: Font.Bold
                                }
                                ToolTip.text: modelData.name
                                ToolTip.visible: swatchMouse.containsMouse
                                ToolTip.delay: 300
                                MouseArea {
                                    id: swatchMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    onClicked: {
                                        let v = {}
                                        v[ledRow.modelData.key + "Value"] = parent.modelData.value
                                        // (no channel: on lights full and off dim, their defaults; a colour
                                        // for "paused" on an APC mini mk2 pad lights full, as it always did)
                                        if (editor.rgbPad && ledRow.channel === 0 && ledRow.modelData.key === "paused"
                                                && editor.dimmedPads)
                                            v.pausedChannel = 7
                                        Core.mapping.updateMapping(editor.mid, v)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            RowLayout {
                Layout.topMargin: 12
                Layout.fillWidth: true
                AppButton {
                    Layout.fillWidth: true
                    text: qsTr("Duplicate")
                    iconGlyph: Theme.iconCopy
                    onClicked: { commitEdits(); editor.duplicated(Core.mapping.duplicateMapping(editor.mid)) }
                }
                AppButton {
                    Layout.fillWidth: true
                    objectName: "mappingDelete"
                    text: qsTr("Delete")
                    iconGlyph: Theme.iconTrash
                    accentColor: Theme.danger
                    onClicked: editor.askRemove()
                    ConfirmDialog { id: confirm }
                }
            }
        }
    }
}
