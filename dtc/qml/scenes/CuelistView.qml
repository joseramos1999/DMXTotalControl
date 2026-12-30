/*
  DMX Total Control
  CuelistView.qml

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
 * The cues of a cuelist: a cue holds only what it changes, the rest
 * tracks from the cues before it. Cues are recorded from the programmer,
 * updated (the change goes on to the next cues, or only into this one) and
 * loaded back to edit them. Ctrl/Shift+click selects several cues to change
 * their times, trigger or flags together. The details of the selected cue:
 * what the stage shows on it (the tracking sheet), the times of its
 * attributes and fixtures, and its link and actions. Undo and Redo (Ctrl+Z,
 * Ctrl+Y) go through the edits of the cuelist.
 *
 * (Not CuelistEditor.qml: that name is the C++ type of Core.cuelists.)
 */
Item {
    id: view

    property var info: ({})
    readonly property int fid: info.id !== undefined ? info.id : -1

    /** A problem to show (the page shows the messages of Core.cuelists itself) */
    signal message(string text)

    /** The cues, as Core.cuelists.cues() gives them */
    property var cues: []
    property var selected: []
    readonly property int current: selected.length ? selected[selected.length - 1] : -1
    readonly property var currentCue: current >= 0 && current < cues.length ? cues[current] : ({})
    readonly property bool hasProgrammer: Core.programmer.hasValues || Core.programmer.fxLayers.length > 0

    /** Where the list is: { running, cue, next, cueNumber, ... } */
    readonly property var status: {
        Core.playbacks.revision
        return fid >= 0 ? Core.playbacks.functionStatus(fid) : ({})
    }
    readonly property real progress: {
        Core.playbacks.progressRevision
        Core.playbacks.revision
        return fid >= 0 && status.running ? Core.playbacks.functionStatus(fid).progress : 0
    }
    /** The number a new cue gets after the selected one */
    readonly property string recordNumber: {
        cues
        return fid >= 0 ? Core.cuelists.nextNumber(fid, current) : ""
    }
    /** The cue the programmer holds, when it is one of these */
    readonly property int editingUid: Core.cuelists.editing.id === fid ? Core.cuelists.editing.uid : -1
    /** Room for the details of the cue beside the cues */
    readonly property bool sideBySide: width >= 1150
    /** The details of the cue: -1 automatic (shown when there is room beside the cues), 0 hidden, 1 shown */
    property int sheetMode: -1
    readonly property bool sheetShown: sheetMode < 0 ? sideBySide : sheetMode === 1
    /** Their tab: "tracking" (the tracking sheet), "times" or "links" (link and actions) */
    property string detailsTab: "tracking"
    /** The next cue is a jump of a link: "↺ 1/3" (the jump, of how many), "↺" when always */
    readonly property string linkMark: status.linkJump > 0
                                       ? " ↺" + (status.linkCount > 0 ? " " + status.linkJump + "/" + status.linkCount : "")
                                       : ""
    /** The options of the list, read again with its cues */
    readonly property var listOptions: {
        cues
        return fid >= 0 ? Core.cuelists.options(fid) : ({})
    }
    /** Move in black is on: the cues show the MIB column (not in a Chase
     *  nor in an Override list) */
    readonly property bool moveInBlack: !!listOptions.moveInBlack && listOptions.mode !== "chase"
                                        && listOptions.mode !== "override"
    /** A Chase: its cues have no trigger; with a change of its own, their
     *  delay and fades don't count (dimmed) */
    readonly property bool chase: listOptions.mode === "chase"
    readonly property bool cueTimesUnused: chase && listOptions.chaseXfade !== undefined && listOptions.chaseXfade >= 0
    /** A Timecode list: its cues have a TIME on a clock instead of a trigger */
    readonly property bool timecode: listOptions.mode === "timecode"
    /** Its clock while it plays (ms), -1 when it has none */
    readonly property real clock: {
        Core.playbacks.progressRevision
        Core.playbacks.revision
        return fid >= 0 && timecode ? Core.playbacks.functionStatus(fid).clock : -1
    }
    /** What Undo and Redo do: { canUndo, canRedo, undo, redo } */
    property int undoRevision: 0
    readonly property var undoInfo: {
        undoRevision
        return fid >= 0 ? Core.cuelists.undoState(fid) : ({})
    }

    function refresh() {
        // the selection follows its cues (by uid): a cue recorded, deleted or
        // renumbered elsewhere moves the rows, not what is selected
        const before = cues
        const keep = selected.filter(i => i >= 0 && i < before.length).map(i => before[i].uid)
        cues = fid >= 0 ? Core.cuelists.cues(fid) : []
        // the model keeps its rows: a change updates them in place
        for (let i = 0; i < cues.length; i++) {
            const c = cues[i]
            const row = { uid: c.uid, number: c.number, name: c.name, note: c.note, trigger: c.trigger,
                          triggerTime: c.triggerTime, fade: c.fade, downFade: c.downFade, delay: c.delay,
                          skip: c.skip, block: c.block, noMib: c.noMib, changes: c.changes, releases: c.releases + c.fxReleases,
                          fx: c.fx, palettesText: c.palettes.join(", "), ownTimes: c.ownTimes, timesText: c.timesText,
                          curve: c.curve, link: c.link, linkNumber: c.linkNumber, linkCount: c.linkCount,
                          actions: c.actions, actionsText: c.actionsText, time: c.time, timeWarning: c.timeWarning }
            if (i < cueModel.count)
                cueModel.set(i, row)
            else
                cueModel.append(row)
        }
        if (cueModel.count > cues.length)
            cueModel.remove(cues.length, cueModel.count - cues.length)
        // the selection stays on the cues it held, where they are now
        let indexOfUid = {}
        for (let i = 0; i < cues.length; i++)
            indexOfUid[cues[i].uid] = i
        let s = keep.map(uid => indexOfUid[uid]).filter(i => i !== undefined)
        if (s.length === 0 && cues.length > 0) {
            // the cue in the programmer, else where it was
            const e = Core.cuelists.editing
            s = [e.id === fid && e.index !== undefined && e.index < cues.length ? e.index
                                                                              : Math.min(cues.length - 1, Math.max(0, current))]
        }
        if (JSON.stringify(s) !== JSON.stringify(selected))
            selected = s
    }

    function select(index, modifiers) {
        if (modifiers & Qt.ShiftModifier && selected.length) {
            let from = Math.min(current, index), to = Math.max(current, index)
            let s = []
            for (let i = from; i <= to; i++) s.push(i)
            selected = s
        } else if (modifiers & Qt.ControlModifier) {
            let s = selected.slice()
            let i = s.indexOf(index)
            if (i >= 0 && s.length > 1) s.splice(i, 1); else if (i < 0) s.push(index)
            selected = s
        } else {
            selected = [index]
        }
    }

    /** The cues a change on row $index applies to: the selection when it holds the row */
    function targets(index) { return selected.indexOf(index) >= 0 ? selected : [index] }

    function cueLabel(cue) {
        if (!cue || cue.number === undefined)
            return ""
        return cue.name && cue.name.length > 0 ? cue.number + " · " + cue.name : cue.number
    }

    function recordCue() {
        const number = recordNumber
        const index = Core.cuelists.recordCue(fid, number, { existing: "ask" })
        if (index === -2)
            existsDialog.ask(fid, number, {}, (i) => view.recorded(i))
        else if (index >= 0)
            recorded(index)
    }
    function recorded(index) {
        selected = [index]
        if (Core.settings.clearAfterRecord)
            Core.programmer.clear()
    }
    /** Update: the programmer into the selected cue; then cleared, as every Record and Update */
    function updateCue(cueOnly, parts) {
        // (only some parts of it: the rest isn't recorded anywhere)
        if (Core.cuelists.updateCue(fid, current, { cueOnly: cueOnly, parts: parts || [] })
                && Core.settings.clearAfterRecord && !(parts && parts.length > 0))
            Core.programmer.clear()
    }
    function loadCue(index, tracked) {
        if (Core.cuelists.loadCue(fid, index, tracked))
            selected = [index]
    }
    /** Only some parts of the selected cue: over what the programmer holds */
    function askLoadParts() {
        partsDialog.ask(qsTr("Load from cue %1").arg(currentCue.number || ""),
                        qsTr("What the stage shows on the cue goes over what the programmer holds; the rest of the programmer stays."),
                        qsTr("Load"), ["intensity", "colour", "position", "beam", "fx"],
                        (parts) => Core.cuelists.loadCue(view.fid, view.current, true, parts))
    }
    /** Undo ($redo: redo) an edit of the cuelist: the first cue it changes is selected */
    function undoStep(redo) {
        if (fid < 0)
            return
        const i = redo ? Core.cuelists.redo(fid) : Core.cuelists.undo(fid)
        if (i >= 0 && i < cues.length)
            selected = [i]
    }
    /** Ctrl+Z and Ctrl+Y in a name or a note with nothing of its own to undo
     *  (nothing typed, or a name entered): the edits of the cuelist */
    function historyKey(event, field) {
        const redo = event.matches(StandardKey.Redo)
        if (event.matches(StandardKey.Undo) ? field.canUndo : (!redo || field.canRedo))
            return
        event.accepted = true
        undoStep(redo)
    }

    onFidChanged: { cueModel.clear(); selected = []; refresh() }
    onCurrentChanged: if (current >= 0) list.positionViewAtIndex(current, ListView.Contain)
    Component.onCompleted: refresh()

    Connections {
        target: Core.cuelists
        function onEdited(id) { if (id === view.fid) view.refresh() }
        /* a cue loaded from elsewhere (command line, playbacks): it is the
         * selected one. (Not editingChanged: every edit of the cuelist says
         * it too, and the selection would jump back to the loaded cue.) */
        function onCueLoaded(id, index) {
            if (id === view.fid && index < view.cues.length && view.current !== index)
                view.selected = [index]
        }
        function onUndoChanged() { view.undoRevision++ }
    }

    // while the cuelist is on screen; a field with something typed to undo
    // keeps them for its own text
    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: view.visible && view.fid >= 0 && !!view.undoInfo.canUndo
        onActivated: view.undoStep(false)
    }
    Shortcut {
        sequences: ["Ctrl+Y", "Ctrl+Shift+Z"]
        enabled: view.visible && view.fid >= 0 && !!view.undoInfo.canRedo
        onActivated: view.undoStep(true)
    }
    // the palettes give the cues their names
    Connections {
        target: Core.palettes
        function onPalettesChanged() { view.refresh() }
    }

    ListModel { id: cueModel }

    // a small on/off box: Skip, Block and Move in black
    component FlagBox: Rectangle {
        id: box
        property bool checked: false
        property string letter: ""
        property color tint: Theme.accent
        signal toggled()
        implicitWidth: 24
        implicitHeight: 24
        radius: 5
        color: checked ? tint : (boxMouse.containsMouse ? Theme.surfaceHover : "transparent")
        border.color: checked ? tint : Theme.borderStrong
        Text {
            anchors.centerIn: parent
            text: box.letter
            color: box.checked ? Theme.textOn(box.tint) : Theme.textDim
            font.pixelSize: Theme.fontSmall
            font.weight: Font.Bold
        }
        MouseArea {
            id: boxMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: box.toggled()
        }
    }

    // Undo or Redo: its tooltip says what it does, also when there is nothing to do
    component HistoryButton: Item {
        id: historyButton
        property string glyph: ""
        property bool available: false
        property string tip: ""
        signal clicked()
        implicitWidth: historyAppButton.implicitWidth
        implicitHeight: 30
        AppButton {
            id: historyAppButton
            anchors.fill: parent
            iconGlyph: historyButton.glyph
            flat: true
            implicitHeight: 30
            enabled: historyButton.available
            onClicked: historyButton.clicked()
        }
        // (a disabled button gets no hover)
        HoverHandler { id: historyHover }
        ToolTip.text: tip
        ToolTip.visible: historyHover.hovered
        ToolTip.delay: 500
    }

    // a column title
    component HeaderText: Text {
        color: Theme.textFaint
        font.weight: Font.Bold
        font.pixelSize: Theme.fontSmall
        elide: Text.ElideRight
    }

    // the widths of the columns, shared by the titles and the rows
    readonly property int wCue: 64
    readonly property int wTrigger: 156
    readonly property int wTime: 62
    readonly property int wChanges: 140
    readonly property int wFlag: 24
    readonly property int wMib: 32
    // (the note gives way to the clock of the changes: the row keeps its width)
    readonly property int wNoteMin: 40

    GridLayout {
        anchors.fill: parent
        columns: view.sideBySide ? 2 : 1
        columnSpacing: 12
        rowSpacing: 12

        Panel {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 1000
            title: qsTr("Cues (%1)").arg(view.cues.length)
            headerItems: [
                // a cuelist of a type of its own: its tag (SUB, CHASE...)
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: modeTagText.text.length > 0
                    width: modeTagText.implicitWidth + 10
                    height: 20
                    radius: 4
                    color: Qt.alpha(Theme.functionColor("Cuelist"), 0.25)
                    border.color: Theme.functionColor("Cuelist")
                    Text {
                        id: modeTagText
                        anchors.centerIn: parent
                        text: Theme.cuelistTag(view.status.mode || "")
                        color: Theme.text
                        font.pixelSize: 10
                        font.weight: Font.Bold
                    }
                },
                // where it is, and its own transport (as a playback: the same state)
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    // (the Live Time of a fade takes its room; with the clock
                    // of a Timecode list, and its tag, a little more)
                    width: Math.min(implicitWidth, liveBar.visible ? (view.clock >= 0 ? 110 : 160) : 300)
                    elide: Text.ElideRight
                    // (a Timecode list: its clock first, after its TC tag;
                    // before the time of its first cue it holds nothing)
                    text: view.status.running
                          ? (view.status.paused ? qsTr("Paused") + " · " : "")
                            + (view.clock >= 0 ? Theme.clockText(view.clock, 1) + " · " : "")
                            + (view.clock >= 0 && !view.status.cueNumber ? qsTr("Before the first cue")
                                                                          : "Q " + view.status.cueNumber)
                            + (view.status.cueName ? " · " + view.status.cueName : "")
                            + (view.status.nextNumber ? "   ▸ " + view.status.nextNumber + view.linkMark : "")
                          : !view.status.nextNumber ? qsTr("Released")
                          : view.status.ruledByFader ? qsTr("Released · the fader plays %1").arg(view.status.nextNumber)
                          : qsTr("Released · GO plays %1").arg(view.status.nextNumber)
                    color: view.status.running ? Theme.success : Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.DemiBold
                },
                // the time of the cue that fades, changed as it runs (as on its playback)
                LiveTimeBar {
                    id: liveBar
                    anchors.verticalCenter: parent.verticalCenter
                    info: view.status
                    functionId: view.fid
                    compact: true
                },
                AppButton {
                    iconGlyph: Theme.iconStepBackward
                    implicitHeight: 28
                    // (a submaster released: the cue its fader starts on)
                    enabled: !!view.status.running || !!view.status.ruledByFader
                    ToolTip.text: qsTr("Back: the cue before")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: Core.playbacks.backFunction(view.fid)
                },
                AppButton {
                    text: qsTr("GO")
                    iconGlyph: Theme.iconPlay
                    implicitHeight: 28
                    primary: true
                    accentColor: Theme.success
                    enabled: view.cues.length > 0
                    ToolTip.text: qsTr("The next cue (the same GO as its playback)")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: Core.playbacks.goFunction(view.fid)
                },
                AppButton {
                    iconGlyph: Theme.iconStop
                    implicitHeight: 28
                    enabled: !!view.status.running
                    ToolTip.text: qsTr("Release the cuelist")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: Core.playbacks.releaseFunction(view.fid)
                }
            ]

            ColumnLayout {
                anchors { fill: parent; margins: 8 }
                spacing: 6

                // record and edit, from the programmer (a narrow list or a long
                // language: Update, Load and Take out keep their icon only, and
                // their name in the tooltip)
                Flow {
                    id: tools
                    Layout.fillWidth: true
                    spacing: 6
                    /** The width under which the names didn't fit (learned) */
                    property real wrapsBelow: 0
                    readonly property bool compact: width < wrapsBelow
                    function check() { if (!compact && implicitHeight > 40) wrapsBelow = width + 1 }
                    onImplicitHeightChanged: Qt.callLater(check)
                    onWidthChanged: Qt.callLater(check)

                    AppButton {
                        text: view.recordNumber.length ? qsTr("Record cue %1").arg(view.recordNumber) : qsTr("Record cue")
                        iconGlyph: Theme.iconRecord
                        accentColor: Theme.danger
                        primary: true
                        implicitHeight: 30
                        enabled: view.hasProgrammer && view.recordNumber.length > 0
                        ToolTip.text: qsTr("The programmer becomes a new cue after the selected one: only what changes from what it tracks")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        onClicked: view.recordCue()
                    }
                    // (the menus of these buttons open under them, with the
                    // glyph of their button before each entry)
                    AppButton {
                        id: updateButton
                        text: (tools.compact ? "" : qsTr("Update") + " ") + "▾"
                        iconGlyph: Theme.iconSave
                        implicitHeight: 30
                        enabled: view.hasProgrammer && view.current >= 0
                        ToolTip.text: Theme.labelled(tools.compact ? qsTr("Update") : "", qsTr("Merge the programmer into the selected cue"))
                        ToolTip.visible: hovered && !updateMenu.visible
                        ToolTip.delay: 500
                        onClicked: updateMenu.popupBelow(updateButton)
                        ActionMenu {
                            id: updateMenu
                            ActionMenuItem {
                                text: qsTr("Update cue %1 (the next cues follow)").arg(view.currentCue.number || "")
                                glyph: Theme.iconSave
                                onTriggered: view.updateCue(false)
                            }
                            ActionMenuItem {
                                text: qsTr("Only this cue (the next cues keep their look)")
                                glyph: Theme.iconSave
                                onTriggered: view.updateCue(true)
                            }
                            ActionMenuItem {
                                text: qsTr("Only some attributes…")
                                glyph: Theme.iconSave
                                onTriggered: partsDialog.ask(qsTr("Update cue %1").arg(view.currentCue.number || ""),
                                                             qsTr("Only what the programmer holds of these goes into the cue (the next cues follow)."),
                                                             qsTr("Update"), Core.programmer.heldParts(), (parts) => view.updateCue(false, parts))
                            }
                        }
                    }
                    AppButton {
                        id: loadButton
                        text: (tools.compact ? "" : qsTr("Load") + " ") + "▾"
                        iconGlyph: Theme.iconSliders
                        implicitHeight: 30
                        enabled: view.current >= 0
                        ToolTip.text: Theme.labelled(tools.compact ? qsTr("Load") : "", qsTr("Put the selected cue in the programmer, to see and change it (double click a cue)"))
                        ToolTip.visible: hovered && !loadMenu.visible
                        ToolTip.delay: 500
                        onClicked: loadMenu.popupBelow(loadButton)
                        ActionMenu {
                            id: loadMenu
                            ActionMenuItem {
                                text: qsTr("What the stage shows on cue %1").arg(view.currentCue.number || "")
                                glyph: Theme.iconSliders
                                onTriggered: view.loadCue(view.current, true)
                            }
                            ActionMenuItem {
                                text: qsTr("Only what cue %1 changes").arg(view.currentCue.number || "")
                                glyph: Theme.iconSliders
                                onTriggered: view.loadCue(view.current, false)
                            }
                            ActionMenuItem {
                                text: qsTr("Only some attributes…")
                                glyph: Theme.iconSliders
                                onTriggered: view.askLoadParts()
                            }
                        }
                    }
                    AppButton {
                        id: takeOutButton
                        text: (tools.compact ? "" : qsTr("Take out") + " ") + "▾"
                        iconGlyph: Theme.iconEraser
                        implicitHeight: 30
                        enabled: view.hasProgrammer && view.current >= 0
                        ToolTip.text: Theme.labelled(tools.compact ? qsTr("Take out") : "", qsTr("The channels of the programmer in the selected cue: take them out, or release them"))
                        ToolTip.visible: hovered && !takeOutMenu.visible
                        ToolTip.delay: 500
                        onClicked: takeOutMenu.popupBelow(takeOutButton)
                        // (an edit of the cue, undone with Ctrl+Z: not red)
                        ActionMenu {
                            id: takeOutMenu
                            ActionMenuItem {
                                text: qsTr("Remove the programmer's channels from cue %1 (they track again)").arg(view.currentCue.number || "")
                                glyph: Theme.iconEraser
                                onTriggered: Core.cuelists.removeFromCue(view.fid, view.current)
                            }
                            // (a release: the glyph of Release the cuelist)
                            ActionMenuItem {
                                text: qsTr("[Release] the programmer's channels in cue %1").arg(view.currentCue.number || "")
                                glyph: Theme.iconStop
                                onTriggered: Core.cuelists.releaseInCue(view.fid, view.current)
                            }
                        }
                    }
                    Rectangle { width: 1; height: 30; color: Theme.border }
                    AppButton {
                        id: copyButton
                        iconGlyph: Theme.iconCopy
                        flat: true
                        implicitHeight: 30
                        enabled: view.current >= 0
                        ToolTip.text: qsTr("Copy the selected cue to the end")
                        ToolTip.visible: hovered && !copyMenu.visible
                        ToolTip.delay: 500
                        onClicked: copyMenu.popupBelow(copyButton)
                        ActionMenu {
                            id: copyMenu
                            ActionMenuItem {
                                text: qsTr("Copy what cue %1 changes").arg(view.currentCue.number || "")
                                glyph: Theme.iconCopy
                                onTriggered: { const i = Core.cuelists.copyCue(view.fid, view.current, "", false); if (i >= 0) view.selected = [i] }
                            }
                            ActionMenuItem {
                                text: qsTr("Copy the whole look of cue %1 (block cue)").arg(view.currentCue.number || "")
                                glyph: Theme.iconCopy
                                onTriggered: { const i = Core.cuelists.copyCue(view.fid, view.current, "", true); if (i >= 0) view.selected = [i] }
                            }
                        }
                    }
                    AppButton {
                        objectName: "cueNumber"
                        text: qsTr("Number…")
                        flat: true
                        implicitHeight: 30
                        enabled: view.current >= 0
                        ToolTip.text: qsTr("Give the selected cues other numbers (also point cues: 2.5)")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        onClicked: view.askNumber(view.current)
                    }
                    // a Timecode list: the selected cue at the time of its clock (it plays)
                    AppButton {
                        visible: view.timecode
                        text: tools.compact ? "" : qsTr("Set to the clock")
                        iconGlyph: Theme.iconClock
                        flat: true
                        implicitHeight: 30
                        enabled: view.current >= 0 && view.clock >= 0
                        ToolTip.text: Theme.labelled(tools.compact ? qsTr("Set to the clock") : "",
                                                     qsTr("Put the selected cue at the time of the clock"))
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        onClicked: Core.cuelists.stampCueTime(view.fid, view.current)
                    }
                    AppButton {
                        iconGlyph: Theme.iconTrash
                        flat: true
                        implicitHeight: 30
                        enabled: view.selected.length > 0
                        ToolTip.text: qsTr("Delete the selected cues")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        onClicked: deleteConfirm.open()
                    }
                    HistoryButton {
                        glyph: Theme.iconUndo
                        available: !!view.undoInfo.canUndo
                        tip: available ? qsTr("Undo: %1 (Ctrl+Z)").arg(view.undoInfo.undo) : qsTr("Nothing to undo")
                        onClicked: view.undoStep(false)
                    }
                    HistoryButton {
                        glyph: Theme.iconRedo
                        available: !!view.undoInfo.canRedo
                        tip: available ? qsTr("Redo: %1 (Ctrl+Y)").arg(view.undoInfo.redo) : qsTr("Nothing to redo")
                        onClicked: view.undoStep(true)
                    }
                    Rectangle { width: 1; height: 30; color: Theme.border }
                    AppButton {
                        text: qsTr("Cue details")
                        iconGlyph: Theme.iconTable
                        flat: !view.sheetShown
                        highlighted: view.sheetShown
                        implicitHeight: 30
                        ToolTip.text: qsTr("The tracking sheet, the times, the link and the actions of the selected cue")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        onClicked: view.sheetMode = view.sheetShown ? 0 : 1
                    }
                }

                // column titles
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    spacing: 8
                    HeaderText { Layout.preferredWidth: view.wCue; Layout.minimumWidth: view.wCue; Layout.maximumWidth: view.wCue; text: qsTr("CUE") }
                    HeaderText { Layout.fillWidth: true; Layout.minimumWidth: 80; Layout.preferredWidth: 150; text: qsTr("NAME") }
                    HeaderText { visible: !view.chase && !view.timecode; Layout.preferredWidth: view.wTrigger; Layout.minimumWidth: view.wTrigger; Layout.maximumWidth: view.wTrigger; text: qsTr("TRIGGER") }
                    HeaderText {
                        visible: view.timecode
                        Layout.preferredWidth: view.wTrigger; Layout.minimumWidth: view.wTrigger; Layout.maximumWidth: view.wTrigger
                        text: qsTr("TIME")
                        horizontalAlignment: Text.AlignRight
                        rightPadding: 6
                        ToolTip.text: qsTr("The time of the cue on the clock")
                        ToolTip.visible: timeMouse.containsMouse
                        ToolTip.delay: 400
                        MouseArea { id: timeMouse; anchors.fill: parent; hoverEnabled: true }
                    }
                    HeaderText { opacity: view.cueTimesUnused ? 0.4 : 1; Layout.preferredWidth: view.wTime; Layout.minimumWidth: view.wTime; Layout.maximumWidth: view.wTime; text: qsTr("DELAY"); horizontalAlignment: Text.AlignRight; rightPadding: 6 }
                    HeaderText { opacity: view.cueTimesUnused ? 0.4 : 1; Layout.preferredWidth: view.wTime; Layout.minimumWidth: view.wTime; Layout.maximumWidth: view.wTime; text: qsTr("FADE"); horizontalAlignment: Text.AlignRight; rightPadding: 6 }
                    HeaderText {
                        opacity: view.cueTimesUnused ? 0.4 : 1
                        Layout.preferredWidth: view.wTime; Layout.minimumWidth: view.wTime; Layout.maximumWidth: view.wTime
                        text: qsTr("DOWN")
                        horizontalAlignment: Text.AlignRight
                        rightPadding: 6
                        ToolTip.text: qsTr("Fade of the dimmers that go down; = is the same as the fade")
                        ToolTip.visible: downMouse.containsMouse
                        ToolTip.delay: 400
                        MouseArea { id: downMouse; anchors.fill: parent; hoverEnabled: true }
                    }
                    HeaderText { Layout.preferredWidth: view.wChanges; Layout.minimumWidth: view.wChanges; Layout.maximumWidth: view.wChanges; text: qsTr("CHANGES") }
                    HeaderText {
                        Layout.preferredWidth: view.wFlag; Layout.minimumWidth: view.wFlag; Layout.maximumWidth: view.wFlag
                        text: "S"
                        horizontalAlignment: Text.AlignHCenter
                        ToolTip.text: qsTr("Skip (cue only): what the cue changes doesn't go on to the next cues")
                        ToolTip.visible: skipMouse.containsMouse
                        ToolTip.delay: 400
                        MouseArea { id: skipMouse; anchors.fill: parent; hoverEnabled: true }
                    }
                    HeaderText {
                        Layout.preferredWidth: view.wFlag; Layout.minimumWidth: view.wFlag; Layout.maximumWidth: view.wFlag
                        text: "B"
                        horizontalAlignment: Text.AlignHCenter
                        ToolTip.text: qsTr("Block: Record and Update also store the values equal to the ones it tracks")
                        ToolTip.visible: blockMouse.containsMouse
                        ToolTip.delay: 400
                        MouseArea { id: blockMouse; anchors.fill: parent; hoverEnabled: true }
                    }
                    HeaderText {
                        visible: view.moveInBlack
                        Layout.preferredWidth: view.wMib; Layout.minimumWidth: view.wMib; Layout.maximumWidth: view.wMib
                        text: qsTr("MIB")
                        horizontalAlignment: Text.AlignHCenter
                        ToolTip.text: qsTr("Move in black: this cue is prepared while its fixtures are dark (off: its moves are seen)")
                        ToolTip.visible: mibMouse.containsMouse
                        ToolTip.delay: 400
                        MouseArea { id: mibMouse; anchors.fill: parent; hoverEnabled: true }
                    }
                    HeaderText { Layout.fillWidth: true; Layout.minimumWidth: view.wNoteMin; Layout.preferredWidth: 150; text: qsTr("NOTE") }
                }

                ListView {
                    id: list
                    objectName: "cueList"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 3
                    boundsBehavior: Flickable.StopAtBounds
                    model: cueModel
                    ScrollBar.vertical: AppScrollBar {}
                    // (the selection goes with its cues: refresh())
                    RowDrag {
                        id: cueDrag
                        list: list
                        onDropped: (from, before) => Core.cuelists.moveCues(view.fid, view.targets(from), before)
                    }

                    delegate: Rectangle {
                        id: row
                        required property int index
                        required property var model
                        objectName: "cue" + index
                        // (out of sight while it is dragged: the press is still its own)
                        ListView.delayRemove: cueGrip.pressed
                        readonly property bool isSelected: view.selected.indexOf(index) >= 0
                        readonly property bool isLive: !!view.status.running && view.status.cue === index
                        readonly property bool isNext: view.status.next === index && !isLive
                        width: list.width
                        height: 38
                        radius: Theme.radiusSmall
                        color: isLive ? Qt.alpha(Theme.success, isSelected ? 0.32 : 0.2)
                               : isSelected ? Qt.alpha(Theme.accent, 0.18) : Theme.surfaceRaised
                        border.color: isSelected ? Theme.accent : isNext ? Theme.success : Theme.border
                        border.width: isNext ? 2 : 1

                        // the live cue: a green bar and how far its fade went
                        Rectangle {
                            visible: row.isLive
                            anchors { left: parent.left; top: parent.top; bottom: parent.bottom; margins: 1 }
                            width: 4
                            radius: 2
                            color: Theme.success
                        }
                        Rectangle {
                            visible: row.isLive && view.progress < 1
                            anchors { left: parent.left; bottom: parent.bottom; leftMargin: 6; bottomMargin: 2 }
                            width: (parent.width - 12) * view.progress
                            height: 2
                            color: Theme.success
                        }

                        MouseArea {
                            id: rowMouse
                            anchors.fill: parent
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            onClicked: (ev) => {
                                if (ev.button === Qt.RightButton) {
                                    if (!row.isSelected)
                                        view.select(row.index, 0)
                                    rowMenu.popupAt(rowMouse, ev.x, ev.y)
                                } else {
                                    view.select(row.index, ev.modifiers)
                                }
                            }
                            onDoubleClicked: (ev) => { if (ev.button === Qt.LeftButton) view.loadCue(row.index, true) }
                        }

                        RowLayout {
                            anchors { fill: parent; leftMargin: 10; rightMargin: 10 }
                            spacing: 8

                            // number: the grip of the cue, and a double click gives it another
                            // one; a pen: it is in the programmer
                            Item {
                                Layout.preferredWidth: view.wCue; Layout.minimumWidth: view.wCue; Layout.maximumWidth: view.wCue
                                Layout.fillHeight: true
                                Text {
                                    id: numberText
                                    anchors { left: parent.left; verticalCenter: parent.verticalCenter }
                                    width: Math.min(implicitWidth, parent.width - (penIcon.visible ? 16 : 0))
                                    text: row.model.number
                                    color: row.model.skip ? Theme.warning : Theme.text
                                    font.pixelSize: Theme.fontLarge
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }
                                IconLabel {
                                    id: penIcon
                                    anchors { left: numberText.right; leftMargin: 5; verticalCenter: parent.verticalCenter }
                                    visible: view.editingUid === row.model.uid
                                    icon: Theme.iconPen
                                    size: 10
                                    color: Theme.functionColor("Cuelist")
                                }
                                MouseArea {
                                    id: cueGrip
                                    objectName: "cueGrip"
                                    anchors.fill: parent
                                    preventStealing: true
                                    cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                                    onPressed: (ev) => cueDrag.press(row.index, cueGrip, ev)
                                    onPositionChanged: (ev) => { if (pressed) cueDrag.move(cueGrip, ev) }
                                    onReleased: cueDrag.release()
                                    onCanceled: cueDrag.cancel()
                                    onClicked: (ev) => view.select(row.index, ev.modifiers)
                                    onDoubleClicked: view.askNumber(row.index)
                                    ToolTip.text: qsTr("In the programmer: Update stores the changes")
                                    ToolTip.visible: penIcon.visible && containsMouse
                                    ToolTip.delay: 400
                                    hoverEnabled: true
                                }
                            }
                            TextField {
                                id: nameField
                                Layout.fillWidth: true
                                Layout.minimumWidth: 80
                                Layout.preferredWidth: 150
                                text: row.model.name
                                // out of focus a long text shows its start
                                onTextChanged: if (!activeFocus) cursorPosition = 0
                                Component.onCompleted: cursorPosition = 0
                                placeholderText: qsTr("Name")
                                placeholderTextColor: Theme.textFaint
                                color: Theme.text
                                selectByMouse: true
                                background: Rectangle {
                                    radius: Theme.radiusSmall
                                    color: nameField.activeFocus ? Theme.background : "transparent"
                                    border.color: nameField.activeFocus ? Theme.accent : "transparent"
                                }
                                onActiveFocusChanged: {
                                    if (activeFocus && !row.isSelected)
                                        view.select(row.index, 0)
                                    if (!activeFocus)
                                        cursorPosition = 0
                                }
                                onEditingFinished: if (text !== row.model.name) Core.cuelists.setCueName(view.fid, row.index, text)
                                Keys.onPressed: (event) => view.historyKey(event, nameField)
                                Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && !Core.stopFading
                                Keys.onEscapePressed: { text = Qt.binding(() => row.model.name); focus = false }
                            }
                            // trigger: GO, Follow (after the cue before ends) or Wait (after its
                            // GO); none on a Chase, its speed steps it, nor on a Timecode list
                            RowLayout {
                                visible: !view.chase && !view.timecode
                                Layout.preferredWidth: view.wTrigger; Layout.minimumWidth: view.wTrigger; Layout.maximumWidth: view.wTrigger
                                spacing: 4
                                AppButton {
                                    id: triggerButton
                                    Layout.preferredWidth: 86
                                    implicitHeight: 28
                                    flat: true
                                    text: (row.model.trigger === "follow" ? qsTr("Follow")
                                           : row.model.trigger === "wait" ? qsTr("Wait") : qsTr("GO")) + " ▾"
                                    highlighted: row.model.trigger !== "go"
                                    accentColor: Theme.warning
                                    onClicked: triggerMenu.popupBelow(triggerButton)
                                    // the trigger of the cue: its tick (with several
                                    // cues selected, the one of this row)
                                    ActionMenu {
                                        id: triggerMenu
                                        ActionMenuItem {
                                            text: qsTr("GO: waits for a GO")
                                            glyph: Theme.iconPlay
                                            selected: row.model.trigger === "go"
                                            onTriggered: Core.cuelists.setCueTrigger(view.fid, view.targets(row.index), "go", -1)
                                        }
                                        ActionMenuItem {
                                            text: qsTr("Follow: when the cue before has finished, plus a time")
                                            glyph: Theme.iconStepForward
                                            selected: row.model.trigger === "follow"
                                            onTriggered: Core.cuelists.setCueTrigger(view.fid, view.targets(row.index), "follow", -1)
                                        }
                                        ActionMenuItem {
                                            text: qsTr("Wait: a time after the GO of the cue before")
                                            glyph: Theme.iconClock
                                            selected: row.model.trigger === "wait"
                                            onTriggered: Core.cuelists.setCueTrigger(view.fid, view.targets(row.index), "wait", -1)
                                        }
                                    }
                                }
                                CueTimeField {
                                    Layout.fillWidth: true
                                    visible: row.model.trigger !== "go"
                                    ms: row.model.triggerTime
                                    onActiveFocusChanged: if (activeFocus && !row.isSelected) view.select(row.index, 0)
                                    onCommitted: (v) => Core.cuelists.setCueTrigger(view.fid, view.targets(row.index), "", v)
                                    onHistoryKey: (redo) => view.undoStep(redo)
                                }
                                Item { Layout.fillWidth: true; visible: row.model.trigger === "go" }
                            }
                            // a Timecode list: its time on the clock, and a warning
                            // when it comes before the cue before it
                            RowLayout {
                                visible: view.timecode
                                Layout.preferredWidth: view.wTrigger; Layout.minimumWidth: view.wTrigger; Layout.maximumWidth: view.wTrigger
                                spacing: 4
                                // (the warning before the time: the times line up on the right)
                                IconLabel {
                                    Layout.preferredWidth: 16
                                    opacity: row.model.timeWarning ? 1 : 0
                                    icon: Theme.iconWarning
                                    size: 12
                                    color: Theme.warning
                                    ToolTip.text: qsTr("This cue's time is before the cue before it")
                                    ToolTip.visible: row.model.timeWarning && warningHover.hovered
                                    HoverHandler { id: warningHover }
                                }
                                CueTimeField {
                                    Layout.fillWidth: true
                                    clock: true
                                    ms: row.model.time
                                    onActiveFocusChanged: if (activeFocus && !row.isSelected) view.select(row.index, 0)
                                    onCommitted: (v) => Core.cuelists.setCueTime(view.fid, row.index, v)
                                    onHistoryKey: (redo) => view.undoStep(redo)
                                }
                            }
                            CueTimeField {
                                opacity: view.cueTimesUnused ? 0.4 : 1
                                Layout.preferredWidth: view.wTime; Layout.minimumWidth: view.wTime; Layout.maximumWidth: view.wTime
                                ms: row.model.delay
                                onActiveFocusChanged: if (activeFocus && !row.isSelected) view.select(row.index, 0)
                                onCommitted: (v) => Core.cuelists.setCueTimes(view.fid, view.targets(row.index), -1, -1, v)
                                onHistoryKey: (redo) => view.undoStep(redo)
                            }
                            CueTimeField {
                                opacity: view.cueTimesUnused ? 0.4 : 1
                                Layout.preferredWidth: view.wTime; Layout.minimumWidth: view.wTime; Layout.maximumWidth: view.wTime
                                ms: row.model.fade
                                onActiveFocusChanged: if (activeFocus && !row.isSelected) view.select(row.index, 0)
                                onCommitted: (v) => Core.cuelists.setCueTimes(view.fid, view.targets(row.index), v, -1, -1)
                                onHistoryKey: (redo) => view.undoStep(redo)
                            }
                            CueTimeField {
                                opacity: view.cueTimesUnused ? 0.4 : 1
                                Layout.preferredWidth: view.wTime; Layout.minimumWidth: view.wTime; Layout.maximumWidth: view.wTime
                                allowSame: true
                                same: row.model.downFade < 0
                                ms: Math.max(0, row.model.downFade)
                                sameBase: row.model.fade
                                onActiveFocusChanged: if (activeFocus && !row.isSelected) view.select(row.index, 0)
                                onCommitted: (v) => Core.cuelists.setCueTimes(view.fid, view.targets(row.index), -1, v, -1)
                                onHistoryKey: (redo) => view.undoStep(redo)
                            }
                            // what it changes: channels, FX, releases, palettes
                            Row {
                                Layout.preferredWidth: view.wChanges; Layout.minimumWidth: view.wChanges; Layout.maximumWidth: view.wChanges
                                spacing: 4
                                clip: true
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: row.model.changes
                                    color: row.model.changes > 0 ? Theme.text : Theme.textFaint
                                    font.family: Theme.monoFamily
                                    font.pixelSize: Theme.fontSmall + 1
                                    width: 26
                                }
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: row.model.fx > 0
                                    width: fxBadge.implicitWidth + 8
                                    height: 18
                                    radius: 4
                                    color: Qt.alpha(Theme.functionColor("FXScene"), 0.3)
                                    border.color: Theme.functionColor("FXScene")
                                    Text { id: fxBadge; anchors.centerIn: parent; text: "FX"; color: Theme.text; font.pixelSize: 10; font.weight: Font.Bold }
                                }
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: row.model.releases > 0
                                    width: relBadge.implicitWidth + 8
                                    height: 18
                                    radius: 4
                                    color: Qt.alpha(Theme.danger, 0.2)
                                    border.color: Theme.danger
                                    Text { id: relBadge; anchors.centerIn: parent; text: "[R]"; color: Theme.text; font.pixelSize: 10; font.weight: Font.Bold }
                                }
                                IconLabel {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: row.model.palettesText.length > 0
                                    icon: Theme.iconPalette
                                    size: 11
                                    color: Theme.textDim
                                    ToolTip.text: row.model.palettesText
                                    ToolTip.visible: paletteHover.hovered
                                    HoverHandler { id: paletteHover }
                                }
                                // times of its own for some attributes or fixtures, or a curve
                                IconLabel {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: row.model.ownTimes > 0 || row.model.curve !== "linear"
                                    icon: Theme.iconClock
                                    size: 11
                                    color: Theme.textDim
                                    ToolTip.text: qsTr("Own times: %1").arg(row.model.timesText)
                                    ToolTip.visible: timesHover.hovered
                                    HoverHandler { id: timesHover }
                                }
                                // a link to another cue
                                IconLabel {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: row.model.link > 0
                                    icon: Theme.iconLink
                                    size: 11
                                    // (dim: links don't count in a Chase or a Timecode list)
                                    color: view.chase || view.timecode ? Theme.textFaint : Theme.success
                                    ToolTip.text: row.model.linkCount > 0
                                                  ? qsTr("Then cue %1, %n times", "", row.model.linkCount).arg(row.model.linkNumber)
                                                  : qsTr("Then cue %1, always").arg(row.model.linkNumber)
                                    ToolTip.visible: linkHover.hovered
                                    HoverHandler { id: linkHover }
                                }
                                // what it does when it starts
                                IconLabel {
                                    anchors.verticalCenter: parent.verticalCenter
                                    visible: row.model.actions > 0
                                    icon: Theme.iconBolt
                                    size: 11
                                    color: Theme.warning
                                    ToolTip.text: Theme.labelled(qsTr("%n actions when it starts", "", row.model.actions), row.model.actionsText)
                                    ToolTip.visible: actionsHover.hovered
                                    HoverHandler { id: actionsHover }
                                }
                            }
                            FlagBox {
                                Layout.preferredWidth: view.wFlag; Layout.minimumWidth: view.wFlag; Layout.maximumWidth: view.wFlag
                                Layout.preferredHeight: 24
                                letter: "S"
                                tint: Theme.warning
                                checked: row.model.skip
                                onToggled: Core.cuelists.setCueFlags(view.fid, view.targets(row.index), checked ? 0 : 1, -1)
                            }
                            FlagBox {
                                Layout.preferredWidth: view.wFlag; Layout.minimumWidth: view.wFlag; Layout.maximumWidth: view.wFlag
                                Layout.preferredHeight: 24
                                letter: "B"
                                tint: Theme.category("#f08c00")
                                checked: row.model.block
                                onToggled: Core.cuelists.setCueFlags(view.fid, view.targets(row.index), -1, checked ? 0 : 1)
                            }
                            FlagBox {
                                visible: view.moveInBlack
                                Layout.preferredWidth: view.wMib; Layout.minimumWidth: view.wMib; Layout.maximumWidth: view.wMib
                                Layout.preferredHeight: 24
                                letter: qsTr("MIB")
                                tint: Theme.category("#ae3ec9")
                                checked: !row.model.noMib
                                onToggled: Core.cuelists.setCueMib(view.fid, view.targets(row.index), !checked)
                            }
                            TextField {
                                id: noteField
                                Layout.fillWidth: true
                                Layout.minimumWidth: view.wNoteMin
                                Layout.preferredWidth: 150
                                text: row.model.note
                                // out of focus a long text shows its start
                                onTextChanged: if (!activeFocus) cursorPosition = 0
                                Component.onCompleted: cursorPosition = 0
                                placeholderText: "—"
                                placeholderTextColor: Theme.textFaint
                                color: Theme.textDim
                                font.pixelSize: Theme.fontSmall + 1
                                selectByMouse: true
                                background: Rectangle {
                                    radius: Theme.radiusSmall
                                    color: noteField.activeFocus ? Theme.background : "transparent"
                                    border.color: noteField.activeFocus ? Theme.accent : "transparent"
                                }
                                onActiveFocusChanged: {
                                    if (activeFocus && !row.isSelected)
                                        view.select(row.index, 0)
                                    if (!activeFocus)
                                        cursorPosition = 0
                                }
                                onEditingFinished: if (text !== row.model.note) Core.cuelists.setCueNote(view.fid, row.index, text)
                                Keys.onPressed: (event) => view.historyKey(event, noteField)
                                Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && !Core.stopFading
                                Keys.onEscapePressed: { text = Qt.binding(() => row.model.note); focus = false }
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 40
                        visible: list.count === 0
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: qsTr("No cues yet: set a look in the programmer and record it as cue 1.")
                        color: Theme.textDim
                    }
                }

                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    text: qsTr("Double click a cue to load it in the programmer, its number to change it. Ctrl/Shift+click selects several cues to change their times together. Wheel on a clicked time: ±0.1 s (Shift: 1 s).")
                    color: Theme.textFaint
                    font.pixelSize: Theme.fontSmall
                }
            }
        }

        // the details of the selected cue: what the stage shows on it, its times
        Panel {
            visible: view.sheetShown
            Layout.fillWidth: !view.sideBySide
            Layout.fillHeight: true
            Layout.preferredWidth: 380
            Layout.preferredHeight: 1000
            title: view.detailsTab === "times"
                   ? (view.current < 0 ? qsTr("Times")
                                       : view.selected.length > 1 ? qsTr("Times of %n cues", "", view.selected.length)
                                                                  : qsTr("Times of cue %1").arg(view.cueLabel(view.currentCue)))
                   : view.detailsTab === "links"
                   ? (view.current >= 0 ? qsTr("Link and actions of cue %1").arg(view.cueLabel(view.currentCue))
                                        : qsTr("Link and actions"))
                   : (view.current >= 0 ? qsTr("Cue %1 on stage").arg(view.cueLabel(view.currentCue)) : qsTr("Tracking"))

            ColumnLayout {
                anchors { fill: parent; margins: 8 }
                spacing: 8

                Row {
                    spacing: 0
                    Repeater {
                        model: [{ key: "tracking", text: qsTr("Tracking") }, { key: "times", text: qsTr("Times") },
                                { key: "links", text: qsTr("Link and actions") }]
                        AppButton {
                            required property var modelData
                            text: modelData.text
                            implicitHeight: 28
                            highlighted: view.detailsTab === modelData.key
                            onClicked: view.detailsTab = modelData.key
                        }
                    }
                }
                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: view.detailsTab === "times" ? 1 : view.detailsTab === "links" ? 2 : 0
                    TrackingSheet {
                        cuelistId: view.fid
                        cueIndex: view.current
                    }
                    CueTimesView {
                        cuelistId: view.fid
                        cueIndex: view.current
                        targets: view.selected
                        onHistoryKey: (redo) => view.undoStep(redo)
                    }
                    CueActionsView {
                        cuelistId: view.fid
                        cueIndex: view.current
                    }
                }
            }
        }
    }

    function askNumber(index) {
        if (index < 0 || index >= cues.length)
            return
        const several = targets(index).slice().sort((a, b) => a - b)
        if (several.length > 1) {
            numberPrompt.ask(qsTr("Number of the first of the %n cues (10: 10, 11…; 2.1: 2.1, 2.2…)", "", several.length),
                             cues[several[0]].number, (text) => {
                const error = Core.cuelists.renumberCues(view.fid, several, text)
                if (error.length > 0)
                    view.message(error)
            })
            return
        }
        numberPrompt.ask(qsTr("New number for cue %1").arg(cues[index].number), cues[index].number, (text) => {
            const error = Core.cuelists.renumber(view.fid, index, text)
            if (error.length > 0) {
                view.message(error)
                return
            }
            // the cue may have moved: select it where it is now
            const moved = view.cues.findIndex(c => c.number === text.replace(",", ".") || Number(c.number) === Number(text.replace(",", ".")))
            if (moved >= 0)
                view.selected = [moved]
        })
    }

    /** The menu of the cues (a right click on one, which takes it first when
     *  it isn't selected): what it acts on at the top, its GO, the
     *  programmer, its details, and Delete last. The same glyphs as the
     *  buttons above the cues and the marks of their rows */
    ActionMenu {
        id: rowMenu

        /** The selected cues in the order of the list, while it is open */
        readonly property var picked: visible ? view.selected.slice().sort((a, b) => a - b) : []
        readonly property bool several: picked.length > 1

        // what it acts on: the cue (its number and name, and its cuelist),
        // or how many and which; the glyph of the cuelists
        MenuHeader {
            glyph: Theme.typeIcon("Cuelist")
            glyphColor: Theme.functionColor("Cuelist")
            ringColor: Theme.functionColor("Cuelist")
            number: rowMenu.several ? "" : String(view.currentCue.number || "")
            title: rowMenu.several ? qsTr("%n cue(s)", "", rowMenu.picked.length) : (view.currentCue.name || "")
            subtitle: {
                const p = rowMenu.picked
                if (!rowMenu.several)
                    return Theme.typeLabel("Cuelist") + " · " + (view.info.name || "")
                return p.slice(0, 6).map(i => i < view.cues.length ? view.cues[i].number : "").join(", ")
                       + (p.length > 6 ? " +" + (p.length - 6) : "")
            }
        }
        ActionMenuItem {
            text: qsTr("Go to cue %1").arg(view.currentCue.number || "")
            glyph: Theme.iconPlay
            onTriggered: Core.playbacks.goToFunction(view.fid, view.current)
        }
        MenuSection {}
        // (the glyphs of Load and Update above the cues)
        ActionMenuItem {
            text: qsTr("Load what the stage shows")
            glyph: Theme.iconSliders
            onTriggered: view.loadCue(view.current, true)
        }
        ActionMenuItem {
            text: qsTr("Load only what it changes")
            glyph: Theme.iconSliders
            onTriggered: view.loadCue(view.current, false)
        }
        ActionMenuItem {
            text: qsTr("Update with the programmer")
            glyph: Theme.iconSave
            enabled: view.hasProgrammer
            onTriggered: view.updateCue(false)
        }
        MenuSection {}
        // (the clock and the link of the rows)
        ActionMenuItem {
            text: qsTr("Times…")
            glyph: Theme.iconClock
            onTriggered: { view.detailsTab = "times"; view.sheetMode = 1 }
        }
        ActionMenuItem {
            text: qsTr("Link and actions…")
            glyph: Theme.iconLink
            onTriggered: { view.detailsTab = "links"; view.sheetMode = 1 }
        }
        ActionMenuItem {
            text: qsTr("Number…")
            glyph: Theme.iconPen
            onTriggered: view.askNumber(view.current)
        }
        MenuSection {}
        ActionMenuItem {
            text: qsTr("Delete…")
            glyph: Theme.iconTrash
            danger: true
            onTriggered: deleteConfirm.open()
        }
    }

    TextPrompt { id: numberPrompt }
    CueExistsDialog { id: existsDialog }
    PartsDialog { id: partsDialog }

    Popup {
        id: deleteConfirm
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 440
        modal: true
        padding: 18
        onOpened: keepLook.checked = true
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
        contentItem: ColumnLayout {
            spacing: 12
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: view.selected.length > 1 ? qsTr("Delete %n cues?", "", view.selected.length)
                                               : qsTr("Delete cue %1?").arg(view.cueLabel(view.currentCue))
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
            }
            CheckBox {
                id: keepLook
                text: qsTr("Keep the look of the next cues")
                checked: true
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: keepLook.checked
                      ? qsTr("What it changes moves into the next cue, so the cues after it look the same.")
                      : qsTr("The next cues track from the cue before it, so they may look different.")
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                AppButton { text: qsTr("Cancel"); onClicked: deleteConfirm.close() }
                AppButton {
                    text: qsTr("Delete")
                    primary: true
                    accentColor: Theme.danger
                    onClicked: {
                        // the cue that takes the place of the first one deleted is selected
                        const first = Math.min(...view.selected)
                        Core.cuelists.removeCues(view.fid, view.selected, keepLook.checked)
                        view.selected = view.cues.length > 0 ? [Math.min(first, view.cues.length - 1)] : []
                        deleteConfirm.close()
                    }
                }
            }
        }
    }
}
