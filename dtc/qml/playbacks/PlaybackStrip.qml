/*
  DMX Total Control
  PlaybackStrip.qml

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
 * A playback, the way the playback bar shows it: the name (a click
 * selects it, the × releases it), the cue it plays and the next one, three
 * buttons (GO, Pause/Back and Flash unless the properties say otherwise)
 * and the fader, which is its intensity master. An empty playback takes a
 * new cuelist from the programmer or a scene ("+", or a scene dropped on
 * it). Shared by the Playbacks page and the SHOW.
 */
Rectangle {
    id: strip

    /** The playback page (-1: the current one, it follows the page changes) */
    property int page: -1
    property int slot: 0
    /** Scenes dropped on it replace what it holds (else only an empty one takes them) */
    property bool editing: false
    /** Record + a playback: a click records the programmer on it */
    property bool recordMode: false
    /** Low: one line of cue, smaller buttons */
    property bool compact: false
    /** Too low for all of it (a short section of the SHOW): button 2 goes,
     *  so the fader and the flash stay */
    readonly property bool tight: compact && height > 0 && height < 240
    /** Buttons 2 and 3, and the cue lines */
    property bool showBack: true
    property bool showFlash: true
    property bool showCue: true
    /** The item dragged from a list of scenes ({ functionId }) */
    property Item dragSource: null
    /** Its name takes it to another place: dragSource with fromPage and
     *  fromSlot, once movePressed() put it under the pointer */
    property bool movable: false
    signal movePressed(var area, var ev)
    /** A locked SHOW: it plays, and that's all (no menu, nothing to add) */
    property bool locked: false

    /** Edit in Scenes */
    signal openScene(int functionId)
    /** A click in record mode (it recorded, or said why not) */
    signal recordClicked()

    // a renamed scene shows its new name
    property int functionsRevision: 0
    Connections {
        target: Core
        function onFunctionsChanged() { strip.functionsRevision++ }
    }

    readonly property var info: {
        Core.playbacks.revision
        strip.functionsRevision
        return Core.playbacks.slotInfo(strip.page, strip.slot)
    }
    readonly property bool empty: strip.info.empty !== false
    /** A fixed page that is gone (a SHOW row on a deleted page): nothing to
     *  put on it, never the same slot of the current page instead */
    readonly property bool pageGone: strip.page >= Core.playbacks.pageCount
    readonly property int playState: strip.info.state !== undefined ? strip.info.state : -1
    readonly property bool running: !!strip.info.running
    readonly property real progress: {
        Core.playbacks.progressRevision
        return strip.info.isCuelist && strip.running ? Core.playbacks.functionStatus(strip.info.functionId).progress
                                                     : (strip.running ? 1 : 0)
    }
    /** The clock of a Timecode list that plays (ms), -1 when it has none */
    readonly property real clock: {
        Core.playbacks.progressRevision
        return strip.info.mode === "timecode" && strip.running ? Core.playbacks.functionStatus(strip.info.functionId).clock : -1
    }
    readonly property color tint: strip.info.color ? Theme.category(strip.info.color) : Theme.functionColor(strip.info.type || "")
    /** An A/B fader: each travel is a GO faded by hand (not the intensity) */
    readonly property bool crossfade: !strip.empty && strip.info.faderMode === "crossfade"
    /** Lock of the programming screens: no recording or changing the playbacks */
    readonly property bool programLocked: Core.settings.lockedScreens.indexOf("program") >= 0
    readonly property bool hasProgrammer: Core.programmer.hasValues || Core.programmer.fxLayers.length > 0
    /** The strip menu is open (the buttons under it hide their tooltips) */
    readonly property bool menuOpen: menuLoader.item ? menuLoader.item.visible : false

    /* the actions of the three buttons: how they look, what they map to */
    function actionText(action) {
        switch (action) {
        case "go": return "GO"
        case "back": return strip.width >= 110 ? qsTr("Back") : ""
        case "pause": return strip.width >= 110 ? qsTr("Pause") : ""
        case "release": return qsTr("Release")
        case "flash": return qsTr("Flash")
        case "flashGo": return qsTr("Flash+GO")
        case "toggle": return qsTr("On/Off")
        case "select": return qsTr("Select")
        default: return ""
        }
    }
    function actionIcons(action) {
        switch (action) {
        case "back": return [Theme.iconStepBackward]
        case "pauseBack": return [Theme.iconPause, Theme.iconStepBackward]
        case "pause": return [Theme.iconPause]
        default: return []
        }
    }
    function actionTarget(action) {
        switch (action) {
        case "go": return "playbackGo"
        case "back": return "playbackBack"
        case "pauseBack": return "playbackPauseBack"
        case "flash": return "playbackFlash"
        case "release": return "playbackRelease"
        case "select": return "playbackSelect"
        default: return ""
        }
    }
    function actionTip(action) {
        switch (action) {
        case "go": return strip.info.ruledByFader && !strip.running ? qsTr("GO: the cue its fader starts it on")
                                                                    : qsTr("GO: the next cue (starts it when it is off)")
        case "back": return qsTr("Back: the cue before")
        case "pauseBack": return qsTr("Pause / Back: pauses a fade, else the cue before")
        case "pause": return qsTr("Pause")
        case "release": return qsTr("Release")
        case "flash": return qsTr("Flash: at full while pressed")
        case "flashGo": return qsTr("Flash + GO: at full while pressed, and the next cue")
        case "toggle": return qsTr("On / off")
        case "select": return qsTr("Select it (Main GO, Record and Update work on it)")
        default: return ""
        }
    }
    /** Lit: the colour, or "" when it is dark */
    function actionLit(action) {
        switch (action) {
        case "go": return strip.playState >= 1 ? Theme.success : ""
        case "toggle": return strip.running ? Theme.success : ""
        case "pauseBack":
        case "pause": return strip.playState === 3 ? Theme.warning : ""
        case "flash":
        case "flashGo": return strip.info.flashing ? Theme.warning : ""
        case "select": return strip.info.selected ? Theme.warning : ""
        default: return ""
        }
    }
    /** 0 steady, 1 fast (a cue fading or waiting), 2 slow (paused) */
    function actionBlink(action) {
        if (action === "go")
            return strip.playState === 2 ? 1 : strip.playState === 3 ? 2 : 0
        if (action === "pauseBack" || action === "pause")
            return strip.playState === 3 ? 2 : 0
        return 0
    }

    function cueLine() {
        if (strip.empty)
            return ""
        if (!strip.info.isCuelist)
            return Theme.typeLabel(strip.info.type || "")
        // (a Timecode list: its clock first, also before its first cue)
        const tc = strip.running && strip.clock >= 0 ? "TC " + Theme.clockText(strip.clock, 1) : ""
        if (strip.running && strip.info.cueNumber)
            return (tc ? tc + " · " : "") + strip.info.cueNumber + (strip.info.cueName ? " · " + strip.info.cueName : "")
        if (tc)
            return tc
        return strip.info.cueCount > 0 ? qsTr("Released") : qsTr("No cues")
    }
    function nextLine() {
        if (strip.empty)
            return ""
        if (!strip.info.isCuelist)
            return strip.playState === 3 ? qsTr("Paused") : strip.running ? qsTr("On") : qsTr("Off")
        // (the next cue is a jump of a link: ↺ and the jump, of how many)
        const link = strip.info.linkJump > 0
                     ? " ↺" + (strip.info.linkCount > 0 ? " " + strip.info.linkJump + "/" + strip.info.linkCount : "") : ""
        // (a Chase: the BPM it plays at first)
        const beat = strip.info.mode === "chase" && strip.info.chaseBpm > 0
                     ? "♩ " + Math.max(1, Math.round(strip.info.chaseBpm)) : ""
        if (strip.info.nextNumber)
            return (beat ? beat + "  " : "") + "▸ " + strip.info.nextNumber + link
                   + (strip.info.nextName ? " · " + strip.info.nextName : "")
        return beat
    }

    /** The context menu: at $x, $y of $item (a right click), else under the
     *  name (no item: for the screenshots) */
    function openMenu(item, x, y) {
        menuLoader.active = true
        if (item && typeof item === "object")
            menuLoader.item.popupAt(item, x, y)
        else
            menuLoader.item.popupBelow(header)
    }
    /** The Add menu under its button: on the right half of the window, on
     *  the right edge of the button (else the edge of the window pushes it
     *  under the strip on the left) */
    function openAddMenu() {
        const win = strip.Window.window
        addMenu.popupBelow(addButton, !!win && addButton.mapToItem(null, addButton.width / 2, 0).x > win.width / 2)
    }
    function openAssign() {
        if (strip.pageGone)
            return
        assignLoader.active = true
        assignLoader.item.openFor(strip.page, strip.slot)
    }
    function openProperties() {
        propertiesLoader.active = true
        propertiesLoader.item.openFor(strip.page, strip.slot)
    }
    function updateCue(cueOnly) {
        Core.playbacks.select(strip.page, strip.slot)
        Core.playbacks.updateSelected(cueOnly)
    }

    implicitWidth: 120
    implicitHeight: 420
    radius: Theme.radius
    color: strip.empty ? Theme.background : Theme.surface
    border.color: strip.info.selected ? Theme.warning : strip.running ? Qt.alpha(strip.tint, 0.8) : Theme.border
    border.width: strip.info.selected ? 2 : 1

    // a button of the strip: icons and/or a text, lit and blinking by state
    component StripButton: AbstractButton {
        id: sb
        property string act: "none"
        property string label: ""
        property var icons: []
        property string litColor: ""
        property int blink: 0
        property bool big: false
        readonly property bool lit: litColor.length > 0
        property real phase: 1

        focusPolicy: Qt.NoFocus
        hoverEnabled: true
        // (held to play: the row of playbacks doesn't take the press away)
        onPressed: if (act.startsWith("flash")) Core.keepPress(sb)
        implicitHeight: big ? 46 : 32
        opacity: enabled ? 1 : 0.5

        SequentialAnimation on phase {
            running: sb.lit && sb.blink > 0
            loops: Animation.Infinite
            NumberAnimation { to: 0.2; duration: sb.blink === 1 ? 260 : 650 }
            NumberAnimation { to: 1; duration: sb.blink === 1 ? 260 : 650 }
        }

        background: Rectangle {
            radius: Theme.radiusSmall
            color: sb.down ? Theme.surface : sb.hovered ? Theme.surfaceHover : Theme.surfaceRaised
            border.color: sb.lit ? sb.litColor : Theme.border
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                visible: sb.lit
                color: sb.lit ? Theme.fill(sb.litColor) : "transparent"
                opacity: sb.blink > 0 ? sb.phase : 1
            }
        }
        contentItem: Item {
            implicitWidth: row.implicitWidth
            implicitHeight: row.implicitHeight
            Row {
                id: row
                anchors.centerIn: parent
                spacing: 4
                Repeater {
                    model: sb.icons
                    IconLabel {
                        required property string modelData
                        anchors.verticalCenter: parent.verticalCenter
                        icon: modelData
                        size: sb.big ? 15 : 12
                        color: sb.lit ? Theme.textOn(Theme.fill(sb.litColor)) : Theme.text
                    }
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: sb.label.length > 0
                    text: sb.label
                    font.family: Theme.fontFamily
                    font.pixelSize: sb.big ? Theme.fontLarge : Theme.fontSmall + 1
                    font.weight: Font.Bold
                    color: sb.lit ? Theme.textOn(Theme.fill(sb.litColor)) : Theme.text
                }
            }
        }
        // (hidden while the strip menu is open: a right click on the button opens it)
        property bool tipBlocked: false
        ToolTip.visible: hovered && !tipBlocked && ToolTip.text.length > 0
        ToolTip.delay: 700
    }

    // right click anywhere: what can be done with the playback
    MouseArea {
        id: menuMouse
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        enabled: !strip.locked
        onClicked: (ev) => strip.openMenu(menuMouse, ev.x, ev.y)
    }

    ColumnLayout {
        anchors { fill: parent; margins: 6 }
        spacing: strip.compact ? 4 : 6

        // number and name, on its colour: a click selects it, the × releases it
        Item {
            id: header
            Layout.fillWidth: true
            Layout.preferredHeight: tab.height + (strip.compact ? 18 : 36)

            MouseArea {
                id: nameMouse
                anchors.fill: parent
                // (dragged over the tab of another page, that page shows here)
                enabled: !strip.empty || pressed
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                cursorShape: strip.empty ? Qt.ArrowCursor : Qt.PointingHandCursor
                // (the mouse only: a finger moves the row)
                property bool taken: false
                // (true already when it is pressed: set later, the drag never starts)
                preventStealing: !pressed || taken
                drag.target: taken ? strip.dragSource : null
                drag.threshold: 6
                drag.smoothed: false
                onPressed: (ev) => {
                    taken = strip.movable && !strip.programLocked && ev.button === Qt.LeftButton && ev.source === Qt.MouseEventNotSynthesized
                    if (taken)
                        strip.movePressed(nameMouse, ev)
                }
                onPositionChanged: if (drag.active) strip.dragSource.dragging = true
                onReleased: if (taken) strip.dragSource.drop()
                onCanceled: if (taken) strip.dragSource.dragging = false
                onClicked: (ev) => {
                    if (ev.button === Qt.LeftButton)
                        Core.playbacks.select(strip.page, strip.slot)
                    else if (!strip.locked)
                        strip.openMenu(nameMouse, ev.x, ev.y)
                }
            }
            Rectangle {
                id: tab
                anchors { left: parent.left; right: parent.right; top: parent.top }
                height: 20
                radius: 4
                // lit while it plays
                color: strip.empty ? Theme.surfaceRaised : strip.running ? Theme.fill(strip.tint) : Qt.alpha(strip.tint, 0.3)
                Text {
                    id: slotNumber
                    anchors { left: parent.left; leftMargin: 6; verticalCenter: parent.verticalCenter }
                    text: strip.slot + 1
                    color: strip.running ? Theme.textOn(Theme.fill(strip.tint)) : strip.empty ? Theme.textFaint : Theme.text
                    font.family: Theme.monoFamily
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.Bold
                }
                // a cuelist of a type of its own: its tag (SUB, CHASE...)
                Text {
                    id: modeTag
                    anchors { left: slotNumber.right; leftMargin: 6; verticalCenter: parent.verticalCenter }
                    visible: text.length > 0
                    text: strip.empty ? "" : Theme.cuelistTag(strip.info.mode || "")
                    color: slotNumber.color
                    font.pixelSize: Theme.fontSmall - 1
                    font.weight: Font.Bold
                }
                // a scene with steps (a cuelist, an FX at the BPM of the show) that plays: its rhythm, a half a step
                RhythmBar {
                    functionId: !strip.empty && strip.info.functionId !== undefined ? strip.info.functionId : -1
                    litColor: Theme.textOn(Theme.fill(strip.tint))
                    anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter
                              leftMargin: modeTag.visible ? modeTag.x + modeTag.width + 6 : 26; rightMargin: 24 }
                    height: 4
                }
                AbstractButton {
                    id: releaseButton
                    anchors { right: parent.right; rightMargin: 1; verticalCenter: parent.verticalCenter }
                    width: 18
                    height: 18
                    visible: (!strip.empty && strip.running) || Core.mapping.learnMode
                    focusPolicy: Qt.NoFocus
                    hoverEnabled: true
                    background: Rectangle {
                        radius: 9
                        color: releaseButton.down ? Qt.darker(Theme.danger, 1.2) : releaseButton.hovered ? Theme.danger : Qt.rgba(0, 0, 0, 0.3)
                    }
                    contentItem: IconLabel { icon: Theme.iconClose; size: 9; color: releaseButton.hovered ? Theme.textOn(Theme.danger) : Theme.textOnShade }
                    onClicked: Core.playbacks.release(strip.page, strip.slot)
                    ToolTip.text: qsTr("Release")
                    ToolTip.visible: hovered && !strip.menuOpen
                    ToolTip.delay: 600
                    MapTarget { target: ({ target: "playbackRelease", pbPage: strip.page, slot: strip.slot }) }
                }
            }
            Text {
                id: nameText
                anchors { left: parent.left; right: parent.right; top: tab.bottom; topMargin: 3; bottom: parent.bottom }
                text: strip.pageGone ? qsTr("Page deleted") : strip.empty ? qsTr("Empty") : (strip.info.name || "")
                color: strip.empty ? Theme.textFaint : Theme.text
                // a word too long for the strip: a smaller font
                font.pixelSize: longestWord.advanceWidth + 4 > width ? Theme.fontSmall : Theme.fontNormal
                font.weight: strip.empty ? Font.Normal : Font.DemiBold
                font.italic: strip.empty
                // two lines, at word breaks when it can
                wrapMode: Text.Wrap
                maximumLineCount: strip.compact ? 1 : 2
                elide: Text.ElideRight
                lineHeight: 0.9
            }
            TextMetrics {
                id: longestWord
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontNormal
                font.weight: Font.DemiBold
                text: nameText.text.split(" ").reduce((a, b) => b.length > a.length ? b : a, "")
            }
            MapTarget {
                anchors.fill: undefined
                anchors { left: parent.left; top: tab.bottom; bottom: parent.bottom; right: parent.right }
                visible: !strip.empty
                target: ({ target: "playbackSelect", pbPage: strip.page, slot: strip.slot })
            }
        }

        // the cue it plays, the next one, how far its fade went
        ColumnLayout {
            Layout.fillWidth: true
            visible: strip.showCue && !strip.empty
            spacing: 2

            Text {
                Layout.fillWidth: true
                visible: !strip.empty
                text: strip.cueLine()
                color: strip.playState === 3 ? Theme.warning
                     : strip.running && strip.info.isCuelist ? Theme.success
                     : strip.running ? Theme.text : Theme.textDim
                font.pixelSize: Theme.fontSmall + 1
                font.weight: strip.running ? Font.Bold : Font.Normal
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                visible: !strip.empty && !strip.compact
                text: strip.nextLine()
                color: Theme.textFaint
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 3
                visible: !strip.empty
                radius: 1.5
                color: Theme.background
                Rectangle {
                    width: parent.width * Math.max(0, Math.min(1, strip.progress))
                    height: parent.height
                    radius: 1.5
                    color: strip.playState === 3 ? Theme.warning : Theme.success
                    visible: strip.running
                }
            }
        }

        // an empty playback: a cuelist from the programmer, or a scene
        AppButton {
            id: addButton
            Layout.fillWidth: true
            Layout.preferredHeight: strip.compact ? 26 : 36
            visible: strip.empty
            enabled: !strip.programLocked && !strip.locked && !strip.pageGone
            text: strip.width >= 110 ? qsTr("Add") : ""
            iconGlyph: Theme.iconPlus
            flat: true
            onClicked: strip.openAddMenu()
            ToolTip.text: qsTr("A new cuelist from the programmer, or a scene")
            // (hidden under its menu, and under the strip menu of a right click)
            ToolTip.visible: hovered && !addMenu.visible && !strip.menuOpen
            ToolTip.delay: 600

            // (the glyphs of Record and of the Assign button of the page)
            ActionMenu {
                id: addMenu
                ActionMenuItem {
                    text: qsTr("New cuelist from the programmer")
                    glyph: Theme.iconRecord
                    enabled: strip.hasProgrammer
                    onTriggered: Core.playbacks.recordToSlot(strip.page, strip.slot)
                }
                ActionMenuItem {
                    text: qsTr("Put a scene here…")
                    glyph: Theme.iconList
                    onTriggered: strip.openAssign()
                }
            }
        }

        // button 1 (GO) and button 2 (Pause / Back)
        StripButton {
            id: button1
            Layout.fillWidth: true
            big: !strip.compact
            act: strip.info.button1 || "go"
            // (learn mode: the controls of an empty playback can be mapped too)
            enabled: (!strip.empty && act !== "none") || Core.mapping.learnMode
            label: strip.actionText(act)
            icons: strip.actionIcons(act)
            litColor: strip.actionLit(act)
            blink: strip.actionBlink(act)
            ToolTip.text: strip.actionTip(act)
            tipBlocked: strip.menuOpen
            onPressed: Core.playbacks.pressButton(strip.page, strip.slot, 1, true)
            onReleased: Core.playbacks.pressButton(strip.page, strip.slot, 1, false)
            onCanceled: Core.playbacks.pressButton(strip.page, strip.slot, 1, false)
            // (learnt on a colour pad, its LED takes the colour of the
            // playback, as its three buttons: ledFrom)
            MapTarget {
                visible: strip.actionTarget(button1.act).length > 0
                target: ({ target: strip.actionTarget(button1.act), pbPage: strip.page, slot: strip.slot, ledFrom: "slot" })
            }
        }
        StripButton {
            id: button2
            Layout.fillWidth: true
            visible: strip.showBack && !strip.tight
            act: strip.info.button2 || "pauseBack"
            // (learn mode: the controls of an empty playback can be mapped too)
            enabled: (!strip.empty && act !== "none") || Core.mapping.learnMode
            label: strip.actionText(act)
            icons: strip.actionIcons(act)
            litColor: strip.actionLit(act)
            blink: strip.actionBlink(act)
            ToolTip.text: strip.actionTip(act)
            tipBlocked: strip.menuOpen
            onPressed: Core.playbacks.pressButton(strip.page, strip.slot, 2, true)
            onReleased: Core.playbacks.pressButton(strip.page, strip.slot, 2, false)
            onCanceled: Core.playbacks.pressButton(strip.page, strip.slot, 2, false)
            MapTarget {
                visible: strip.actionTarget(button2.act).length > 0
                target: ({ target: strip.actionTarget(button2.act), pbPage: strip.page, slot: strip.slot, ledFrom: "slot" })
            }
        }

        // the fader: the intensity of what it plays, or an A/B crossfade
        // (where it is, and how far the crossfade is)
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 60

            VFader {
                id: fader
                objectName: "playbackFader"
                anchors { top: parent.top; bottom: levelText.top; bottomMargin: 2; horizontalCenter: parent.horizontalCenter }
                implicitWidth: 44
                from: 0
                to: 1
                stepSize: 0
                // the keys belong to the page (Space = GO, PgUp/PgDown = pages)
                focusPolicy: Qt.NoFocus
                enabled: !strip.empty || Core.mapping.learnMode
                fillColor: strip.empty ? Theme.border : strip.tint
                value: strip.crossfade ? (strip.info.xfadePos || 0) : strip.info.level !== undefined ? strip.info.level : 0
                resetValue: value > 0.5 ? 0 : 1
                onUserMoved: (v) => Core.playbacks.setLevel(strip.page, strip.slot, v)
                // (a right click on it: the strip menu, as anywhere on the strip)
                onContextClicked: (x, y) => { if (!strip.locked) strip.openMenu(fader, x, y) }
                MapTarget {
                    target: ({ target: "playbackFader", pbPage: strip.page, slot: strip.slot })
                }
            }
            Text {
                id: levelText
                objectName: "playbackLevel"
                anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
                text: strip.empty ? ""
                    : strip.crossfade ? qsTr("A/B") + (strip.running ? " " + Math.round(Math.max(0, Math.min(1, strip.progress)) * 100) + "%" : "")
                    : Math.round((strip.info.level || 0) * 100) + "%"
                color: (strip.info.level || 0) < 0.05 && !strip.empty && !strip.crossfade ? Theme.textFaint : Theme.textDim
                font.family: Theme.monoFamily
                font.pixelSize: Theme.fontSmall
                MouseArea {
                    anchors { fill: parent; margins: -3 }
                    enabled: !strip.empty && !strip.crossfade && !strip.locked
                    hoverEnabled: true
                    ToolTip.text: qsTr("Double click to type it")
                    ToolTip.visible: containsMouse
                    ToolTip.delay: 700
                    onDoubleClicked: {
                        // (the page shown now: another one may come before the answer)
                        const page = Core.playbacks.resolvePage(strip.page), slot = strip.slot
                        promptLoader.active = true
                        promptLoader.item.ask(qsTr("Level (0 to 100 %)"), String(Math.round((strip.info.level || 0) * 100)), (text) => {
                            const level = Theme.parseNumber(text, -1)
                            if (level >= 0)
                                Core.playbacks.setLevel(page, slot, Math.min(100, level) / 100)
                        })
                    }
                }
            }
        }

        // button 3 (Flash)
        StripButton {
            id: button3
            objectName: "playbackButton3"
            Layout.fillWidth: true
            visible: strip.showFlash
            act: strip.info.button3 || "flash"
            // (learn mode: the controls of an empty playback can be mapped too)
            enabled: (!strip.empty && act !== "none") || Core.mapping.learnMode
            label: strip.actionText(act)
            icons: strip.actionIcons(act)
            litColor: strip.actionLit(act)
            blink: strip.actionBlink(act)
            ToolTip.text: strip.actionTip(act)
            tipBlocked: strip.menuOpen
            onPressed: Core.playbacks.pressButton(strip.page, strip.slot, 3, true)
            onReleased: Core.playbacks.pressButton(strip.page, strip.slot, 3, false)
            onCanceled: Core.playbacks.pressButton(strip.page, strip.slot, 3, false)
            MapTarget {
                visible: strip.actionTarget(button3.act).length > 0
                target: ({ target: strip.actionTarget(button3.act), pbPage: strip.page, slot: strip.slot, ledFrom: "slot" })
            }
        }
    }

    // a scene dragged from a list: an empty playback takes it (any, while assigning)
    DropArea {
        id: drop
        anchors.fill: parent
        readonly property bool moving: strip.movable && strip.dragSource.fromSlot >= 0
        enabled: (moving || strip.editing || strip.empty) && !strip.programLocked && !strip.locked && !strip.pageGone
        keys: ["dtc-show-scene", "dtc-playback"]
        onDropped: (ev) => {
            // (its page as it is now: -1 would be the current page)
            const p = Core.playbacks.resolvePage(strip.page)
            if (p >= 0 && moving)
                Core.playbacks.moveSlot(strip.dragSource.fromPage, strip.dragSource.fromSlot, p, strip.slot)
            else if (p >= 0 && strip.dragSource && strip.dragSource.functionId >= 0)
                Core.playbacks.assign(p, strip.slot, strip.dragSource.functionId)
            ev.accept()
        }
    }
    Rectangle {
        anchors.fill: parent
        z: 40
        visible: drop.containsDrag
        radius: strip.radius
        color: Qt.alpha(Theme.accent, 0.25)
        border.color: Theme.accent
        border.width: 2
    }

    // Record armed: a click records the programmer here
    Rectangle {
        anchors.fill: parent
        z: 60
        visible: strip.recordMode
        radius: strip.radius
        // a scene can't take cues: it stays grey
        readonly property bool takes: !strip.pageGone && (strip.empty || !!strip.info.isCuelist)
        color: !takes ? Qt.alpha(Theme.background, 0.4) : recordMouse.containsMouse ? Qt.alpha(Theme.danger, 0.3) : Qt.alpha(Theme.danger, 0.1)
        border.color: takes ? Theme.danger : Theme.borderStrong
        border.width: 2

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - 8, recordText.implicitWidth + 12)
            height: recordText.implicitHeight + 10
            radius: Theme.radiusSmall
            color: parent.takes ? Theme.danger : Theme.surfaceHover
            Text {
                id: recordText
                anchors.centerIn: parent
                width: Math.min(implicitWidth, parent.parent.width - 20)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: strip.empty ? qsTr("New cuelist")
                    : strip.info.isCuelist ? qsTr("Record cue %1").arg(Core.cuelists.nextNumber(strip.info.functionId, -1))
                    : qsTr("Holds a scene")
                color: parent.parent.takes ? Theme.textOn(Theme.danger) : Theme.textDim
                font.pixelSize: Theme.fontSmall
                font.weight: Font.Bold
            }
        }
        MouseArea {
            id: recordMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                if (!strip.pageGone)
                    Core.playbacks.recordToSlot(strip.page, strip.slot)
                strip.recordClicked()
            }
        }
    }

    // created when they are needed: a page has up to 20 playbacks
    Loader {
        id: menuLoader
        active: false
        sourceComponent: Component {
            /** The menu of the playback: what it holds, the programmer
             *  recorded on it, its properties, and clearing it last. With the
             *  programming screens locked, a lock on what they lock */
            ActionMenu {
                id: stripMenu
                readonly property string lockMark: strip.programLocked ? Theme.iconLock : ""

                // the playback: its number, name and colour, the glyph of the
                // type of what it holds (empty: the glyph of the Playbacks
                // page), and what it holds
                MenuHeader {
                    glyph: strip.empty ? Theme.iconStepForward : Theme.typeIcon(strip.info.type || "")
                    glyphColor: strip.empty ? Theme.textDim : Theme.readable(strip.tint)
                    ringColor: strip.empty ? Theme.border : strip.tint
                    number: String(strip.slot + 1)
                    title: nameText.text
                    // (the tag of the strip: SUB, CHASE...)
                    detail: strip.empty ? "" : Theme.cuelistTag(strip.info.mode || "")
                    subtitle: strip.empty ? ""
                            : strip.info.isCuelist ? Theme.typeLabel(strip.info.type) + " · " + qsTr("%n cue(s)", "", strip.info.cueCount || 0)
                            : Theme.typeLabel(strip.info.type || "")
                }
                ActionMenuItem {
                    text: qsTr("Assign a scene…")
                    glyph: Theme.iconList
                    mark: stripMenu.lockMark
                    enabled: !strip.programLocked && !strip.pageGone
                    onTriggered: strip.openAssign()
                }
                // (the glyph of the Scenes page, as Open in Scenes elsewhere)
                ActionMenuItem {
                    text: qsTr("Edit in Scenes")
                    glyph: Theme.iconWand
                    enabled: !strip.empty
                    onTriggered: strip.openScene(strip.info.functionId)
                }

                // recording and updating need values in the programmer: the
                // title says when it has none
                MenuSection {
                    title: qsTr("Programmer")
                    stateText: strip.hasProgrammer ? "" : qsTr("Empty")
                }
                ActionMenuItem {
                    text: strip.empty ? qsTr("Record a new cuelist")
                        : qsTr("Record cue %1").arg(strip.info.isCuelist ? Core.cuelists.nextNumber(strip.info.functionId, -1) : "")
                    glyph: Theme.iconRecord
                    mark: stripMenu.lockMark
                    // (a scene takes no cues)
                    hint: !strip.programLocked && !strip.empty && !strip.info.isCuelist ? qsTr("Holds a scene") : ""
                    enabled: !strip.programLocked && !strip.pageGone && strip.hasProgrammer && (strip.empty || !!strip.info.isCuelist)
                    onTriggered: Core.playbacks.recordToSlot(strip.page, strip.slot)
                }
                // (the glyph of the Update buttons)
                ActionMenuItem {
                    text: qsTr("Update the current cue (the next cues follow)")
                    glyph: Theme.iconSave
                    mark: stripMenu.lockMark
                    enabled: !strip.programLocked && strip.hasProgrammer && !!strip.info.isCuelist
                    onTriggered: strip.updateCue(false)
                }
                ActionMenuItem {
                    text: qsTr("Update only the current cue")
                    glyph: Theme.iconSave
                    mark: stripMenu.lockMark
                    enabled: !strip.programLocked && strip.hasProgrammer && !!strip.info.isCuelist
                    onTriggered: strip.updateCue(true)
                }

                MenuSection {}
                ActionMenuItem {
                    text: qsTr("Properties…")
                    glyph: Theme.iconGear
                    mark: stripMenu.lockMark
                    enabled: !strip.empty && !strip.programLocked
                    onTriggered: strip.openProperties()
                }
                // (the glyph of Release all)
                ActionMenuItem {
                    text: qsTr("Release")
                    glyph: Theme.iconStop
                    enabled: strip.running
                    onTriggered: Core.playbacks.release(strip.page, strip.slot)
                }

                MenuSection {}
                ActionMenuItem {
                    objectName: "playbackClear"
                    text: qsTr("Clear the playback")
                    glyph: Theme.iconTrash
                    danger: true
                    mark: stripMenu.lockMark
                    enabled: !strip.empty && !strip.programLocked
                    onTriggered: {
                        const page = Core.playbacks.resolvePage(strip.page), slot = strip.slot
                        confirmLoader.active = true
                        confirmLoader.item.ask(qsTr("Clear playback %1?").arg(slot + 1),
                                               qsTr("“%1” stays in Scenes, and keeps playing if it plays. The options of this playback are lost.").arg(nameText.text),
                                               text, () => Core.playbacks.clearSlot(page, slot))
                    }
                }
            }
        }
    }
    Loader {
        id: assignLoader
        active: false
        sourceComponent: Component { PlaybackAssignDialog {} }
    }
    Loader {
        id: propertiesLoader
        active: false
        sourceComponent: Component { PlaybackSlotDialog {} }
    }
    Loader {
        id: confirmLoader
        active: false
        sourceComponent: Component { ConfirmDialog {} }
    }
    Loader {
        id: promptLoader
        active: false
        sourceComponent: Component { TextPrompt {} }
    }
}
