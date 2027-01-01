/*
  DMX Total Control
  ProgrammerPage.qml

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
import "../components/planpick.js" as Pick

/**
 * The programmer: select fixtures, set them live, record scenes.
 * Programmer values override playbacks until they are cleared.
 */
Item {
    id: page

    readonly property var swatches: [
        "#ffffff", "#ffd8a8", "#ff0000", "#ff6a00", "#ffbf00", "#ffff00",
        "#80ff00", "#00ff00", "#00ffaa", "#00ffff", "#0080ff", "#0000ff",
        "#6a00ff", "#bf00ff", "#ff00ff", "#ff0080"
    ]

    // The faders are keyed by channel: only a different set of channels rebuilds them,
    // value changes update them in place (a rebuilt delegate would drop the drag)
    // values or FX: what can be recorded or released
    readonly property bool hasContent: Core.programmer.hasValues || Core.programmer.fxLayers.length > 0

    /** The page «Plano»: only the fixtures, on their plan, as wide as the page */
    property bool planPage: false
    // (the keyboard back from what it hides, and the plan whole in its new size)
    onPlanPageChanged: {
        programPlan.resetView()
        if (visible)
            commandBar.focusLine()
    }
    /** Open on the FX view */
    property bool startFx: false
    property bool startPalettes: false
    /** Developer option --fx-import: the FX open, importing this library of FX macros */
    property url startFxImport
    onStartFxImportChanged: if (startFxImport.toString().length > 0) { openFx(); fxPanel.startImport(startFxImport) }
    property bool startKeypad: false
    onStartKeypadChanged: if (startKeypad) commandBar.openKeypad()
    /** Developer option --record: the record dialog open */
    /** A narrow window: the buttons with an icon show only the icon (the tooltip names them) */
    readonly property bool narrow: width < 1200
    /** The header, whose buttons need more room than the rest (the longest language) */
    readonly property bool tight: width < 1560
    property bool startRecord: false
    onStartRecordChanged: if (startRecord) recordDialog.openFor(false)

    signal message(string text, bool isError)

    /** The cue the programmer holds (Load in a cuelist): { id, uid, index, number, name, tracked } */
    readonly property var editing: Core.cuelists.editing
    readonly property string editingList: {
        if (editing.id === undefined)
            return ""
        const f = Core.functions.find(x => x.id === editing.id)
        return f ? f.name : ""
    }
    function updateEditing(cueOnly, parts) {
        const e = editing
        if (e.id === undefined)
            return
        if (Core.cuelists.updateCue(e.id, e.index, { cueOnly: cueOnly, parts: parts || [] })) {
            page.message(qsTr("Cue %1 of %2 updated").arg(e.number).arg(editingList), false)
            // (only some parts of it: the rest isn't recorded anywhere)
            if (Core.settings.clearAfterRecord && !(parts && parts.length > 0))
                Core.programmer.clear()
        }
    }
    function openFx() { channelsPanel.view = "fx" }
    function openPalettes() { channelsPanel.view = "palettes" }

    /** Groups isolated on the plan (Core.programmer): the other fixtures
     *  locked there, as an object used as a set (id → true); none without */
    readonly property var lockedIds: {
        let locked = {}
        if (Core.programmer.isolatedGroups.length === 0)
            return locked
        let inside = {}
        for (const id of Core.programmer.isolatedFixtures)
            inside[id] = true
        for (const f of Core.patch.fixtures)
            if (inside[f.id] !== true)
                locked[f.id] = true
        return locked
    }
    /** The names of the groups isolated, in their order */
    readonly property var isolatedNames: {
        const groups = Core.patch.groups
        return Core.programmer.isolatedGroups.map(id => groups.find(g => g.id === id))
                                             .filter(g => g !== undefined).map(g => g.name)
    }
    /** A click on a group. In the fixture tiles, or with Ctrl/Shift and no
     *  group isolated, it selects its fixtures (Ctrl/Shift adds them). With
     *  the plan in sight a click isolates the group and selects all of it,
     *  in its order; on a group isolated it ends the isolation (the
     *  selection stays); Ctrl/Shift+click on another group isolates it too
     *  and adds its fixtures (on one isolated: all of it selected). «Sumar»
     *  on: as Ctrl/Shift; «Quitar» on: its fixtures out of the selection,
     *  the isolation as it was */
    function clickGroup(group, modifiers) {
        if (Core.programmer.pickMode === "remove") {
            Core.programmer.deselect(group.fixtures)
            return
        }
        const additive = (modifiers & (Qt.ControlModifier | Qt.ShiftModifier)) !== 0 || Core.programmer.pickMode === "add"
        const isolated = Core.programmer.isolatedGroups
        if (!fixturesPanel.planView || (additive && isolated.length === 0))
            Core.programmer.selectFixtures(group.fixtures, additive)
        else if (!additive && isolated.indexOf(group.id) >= 0)
            Core.programmer.endIsolation()
        else
            Core.programmer.isolateGroup(group.id, additive)
    }
    /** A click on a selection of a group: its fixtures, in its order. With
     *  the plan in sight and groups isolated, when some of them are outside:
     *  a plain click isolates its group instead if they are all in it, with
     *  only them selected (else the isolation ends: a selection never
     *  hides); Ctrl/Shift adds only those in the isolation (none: it says
     *  so). «Sumar» on: as Ctrl/Shift; «Quitar» on: its fixtures out of the
     *  selection */
    function clickSelection(selection, modifiers) {
        if (Core.programmer.pickMode === "remove") {
            Core.programmer.deselect(selection.fixtures)
            return
        }
        const additive = (modifiers & (Qt.ControlModifier | Qt.ShiftModifier)) !== 0 || Core.programmer.pickMode === "add"
        const inside = Core.programmer.isolatedFixtures
        if (fixturesPanel.planView && Core.programmer.isolatedGroups.length > 0
                && selection.fixtures.some(id => inside.indexOf(id) < 0)) {
            if (additive) {
                const ids = selection.fixtures.filter(id => inside.indexOf(id) >= 0)
                if (ids.length === 0)
                    page.message(qsTr("No fixture of “%1” is in “%2”").arg(selection.name).arg(page.isolatedNames.join(" + ")), false)
                else
                    Core.programmer.selectFixtures(ids, true)
                return
            }
            const own = Core.patch.groups.find(g => g.id === selection.groupId)
            if (own && selection.fixtures.every(id => own.fixtures.indexOf(id) >= 0)) {
                Core.programmer.isolateGroup(own.id, false, selection.fixtures)
                return
            }
        }
        Core.programmer.selectFixtures(selection.fixtures, additive)
    }

    property var channelKeys: []
    property var channelMap: ({})

    /** What a drag on the empty stage of the plan draws: "band" («Recuadro»),
     *  "lasso" («Lazo») or "stroke" («Trazo»). For the session */
    property string pickTool: "band"
    /** Fixtures picked on the plan or the tiles: $ids with $mode
     *  ("replace", "add", "remove", "toggle": planpick.js apply), one change */
    function pick(ids, mode) {
        const list = Array.from(ids)
        if (mode === "replace" && list.length === 0)
            Core.programmer.clearSelection()
        else if (mode === "replace" || mode === "add")
            Core.programmer.selectFixtures(list, mode === "add")
        else if (mode === "remove")
            Core.programmer.deselect(list)
        else if (list.length === 1)
            Core.programmer.toggle(list[0])
        else
            Core.programmer.selectFixtures(Pick.apply(Core.programmer.selection, list, "toggle"), false)
    }
    /** The menu of fixture $id of the plan (a right click, a finger held on
     *  it) at $x, $y of $item */
    function openFixtureMenu(id, item, x, y) {
        const fixture = Core.patch.fixtures.find(f => f.id === id)
        if (fixture === undefined)
            return
        fixtureMenu.fixture = fixture
        fixtureMenu.groups = Core.patch.groups.filter(g => g.fixtures.indexOf(id) >= 0)
        // (its type, as the legend: those that aren't locked; as the plan
        // reads, the back row, or the highest one, first)
        const type = Core.patch.fixtureTypes.find(t => t.ids.indexOf(id) >= 0)
        fixtureMenu.sameType = type === undefined ? [id]
            : Array.from(Core.patch.planOrder(type.ids.filter(fid => page.lockedIds[fid] !== true), false, true, true, item.front === true))
        fixtureMenu.popupAt(item, x, y)
    }

    /** «Por tipo»: each kind with several models, whole, and then its models
     *  (those that aren't locked): [{ text, kind, colorIndex, ids }] */
    readonly property var typeSets: {
        const types = Core.patch.fixtureTypes.map(t => ({
            text: t.model.length > 0 ? t.model : Theme.kindName(t.kind), kind: t.kind, colorIndex: t.colorIndex,
            ids: Array.from(t.ids).filter(id => page.lockedIds[id] !== true)
        })).filter(t => t.ids.length > 0)
        let sets = []
        for (const kind of Array.from(new Set(types.map(t => t.kind)))) {
            const models = types.filter(t => t.kind === kind)
            if (models.length > 1)
                sets.push({ text: qsTr("%1: all").arg(Theme.kindName(kind)), kind: kind, colorIndex: -1,
                            ids: models.reduce((ids, t) => ids.concat(t.ids), []) })
            sets = sets.concat(models)
        }
        return sets
    }

    function syncChannels() {
        let map = {}, keys = []
        for (let c of Core.programmer.channels) {
            map[c.key] = c
            keys.push(c.key)
        }
        channelMap = map
        if (keys.join("|") !== channelKeys.join("|"))
            channelKeys = keys
    }

    Component.onCompleted: syncChannels()

    // typing on the page goes to the command line (console style)
    onVisibleChanged: if (visible) commandBar.focusLine()
    Keys.onPressed: (event) => {
        if ((event.modifiers & (Qt.ControlModifier | Qt.AltModifier)) !== 0)
            return
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            commandBar.run()
            event.accepted = true
        } else if (event.text.length === 1 && /[0-9@+\-<>\/,a-zA-Z ]/.test(event.text)) {
            commandBar.insertText(event.text)
            event.accepted = true
        }
    }

    Connections {
        target: Core.programmer
        function onChannelsChanged() { page.syncChannels() }
    }

    ColumnLayout {
        anchors { fill: parent; margins: 16 }
        spacing: 14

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
                    text: page.planPage ? qsTr("Plan") : qsTr("Program")
                    color: Theme.text
                    font.pixelSize: Theme.fontTitle
                    font.weight: Font.Bold
                }
                Text {
                    // (DMX Total Control: the values on protected special
                    // effects are kept to be recorded, never sent; alone,
                    // they are all it says)
                    readonly property int held: Core.programmer.heldEffects
                    readonly property string heldText: qsTr("%n special effect channel(s): recorded, not sent", "", held)
                    text: Core.programmer.blind
                          ? fixturesPanel.planView ? qsTr("Blind: the plan shows what you program, the lights don't")
                                                   : qsTr("Blind: the lights don't show what you program")
                          : Core.programmer.hasValues && held === Core.programmer.valuesCount
                          ? heldText + (Core.programmer.fxLayers.length > 0 ? " · " + qsTr("%n FX", "", Core.programmer.fxLayers.length) : "")
                          : Core.programmer.hasValues
                          ? qsTr("%n channel(s) in the programmer — they override the playbacks until you clear them", "", Core.programmer.valuesCount)
                            + (Core.programmer.fxLayers.length > 0 ? " · " + qsTr("%n FX", "", Core.programmer.fxLayers.length) : "")
                            + (held > 0 ? " · " + heldText : "")
                          : Core.programmer.fxLayers.length > 0
                          ? qsTr("%n FX in the programmer — they play over the scenes until you clear them", "", Core.programmer.fxLayers.length)
                          : qsTr("Select fixtures, set their attributes, then record a scene")
                    color: Core.programmer.blind || page.hasContent ? Theme.warning : Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    width: parent.width
                    elide: Text.ElideRight
                    // shortened: all of it on hover
                    HoverHandler { id: subtitleHover }
                    ToolTip.text: text
                    ToolTip.visible: truncated && subtitleHover.hovered
                    ToolTip.delay: 500
                }
            }
            AppButton {
                text: page.tight ? "" : qsTr("Beam on")
                iconGlyph: Theme.iconSun
                enabled: Core.programmer.selection.length > 0
                ToolTip.text: Theme.labelled(page.tight ? qsTr("Beam on") : "", qsTr("Dimmer full and shutter open"))
                ToolTip.visible: hovered
                ToolTip.delay: 500
                onClicked: Core.programmer.beamOn()
            }
            AppButton {
                text: qsTr("Beam off")
                enabled: Core.programmer.selection.length > 0
                onClicked: Core.programmer.beamOff()
            }
            AppButton {
                text: page.tight ? "" : qsTr("Centre")
                iconGlyph: Theme.iconTarget
                enabled: Core.programmer.selection.length > 0
                ToolTip.text: Theme.labelled(page.tight ? qsTr("Centre") : "", qsTr("Pan and tilt to the centre"))
                ToolTip.visible: hovered
                ToolTip.delay: 500
                onClicked: Core.programmer.centreBeam()
            }
            AppButton {
                text: page.tight ? "" : qsTr("Blind")
                iconGlyph: ""
                highlighted: Core.programmer.blind
                accentColor: Theme.warning
                ToolTip.text: Theme.labelled(page.tight ? qsTr("Blind") : "", qsTr("Edit without sending the programmer to the lights"))
                ToolTip.visible: hovered
                ToolTip.delay: 500
                onClicked: Core.programmer.blind = !Core.programmer.blind
            }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 28; color: Theme.border }
            // the time of the jumps, in sight while there is one: it stays
            Text {
                visible: !page.tight
                text: qsTr("Time")
                color: Core.programmer.fade > 0 ? Theme.warning : Theme.textDim
                font.pixelSize: Theme.fontSmall
            }
            TimeSpin {
                objectName: "programmerFade"
                compact: true
                implicitWidth: 116
                to: 6000
                engineValue: Core.programmer.fade
                onEdited: (ms) => Core.programmer.fade = ms
                ToolTip.text: Theme.labelled(page.tight ? qsTr("Time") : "",
                                             qsTr("The time palettes, colour swatches, @ 50, Beam on, Centre, Follow and the resets take. What you move by hand goes at once; gobos, wheels and the shutter jump"))
                ToolTip.visible: hovered
                ToolTip.delay: 500
            }
            // reset all the beams, or the selected ones
            AppButton {
                text: page.tight ? "" : qsTr("Reset all")
                iconGlyph: Theme.iconEraser
                enabled: page.hasContent
                ToolTip.text: Theme.labelled(page.tight ? qsTr("Reset all") : "", qsTr("Release every live edit: the scenes show again"))
                ToolTip.visible: hovered
                ToolTip.delay: 500
                onClicked: Core.programmer.clear(true)
            }
            AppButton {
                text: qsTr("Reset selected")
                enabled: page.hasContent && Core.programmer.selection.length > 0
                ToolTip.text: qsTr("Release the live edits of the selected fixtures")
                ToolTip.visible: hovered
                ToolTip.delay: 500
                onClicked: Core.programmer.resetSelected()
            }
            // the values of the selection, fixed at the output above
            // everything (Patch unparks them)
            AppButton {
                text: page.tight ? "" : qsTr("Park")
                iconGlyph: Theme.iconLock
                enabled: {
                    Core.programmer.valuesCount
                    Core.programmer.selection
                    return Core.safety.canParkProgrammer()
                }
                ToolTip.text: Theme.labelled(page.tight ? qsTr("Park") : "",
                                             qsTr("Park the values of the selected fixtures at the output, above the scenes, the grand master and Stop all; the programmer lets them go. Patch unparks them (right click)"))
                ToolTip.visible: hovered
                ToolTip.delay: 500
                onClicked: Core.safety.parkProgrammer()
            }
            AppButton {
                id: snapshotButton
                text: page.tight ? "" : qsTr("Snapshot")
                iconGlyph: Theme.iconCopy
                ToolTip.text: qsTr("Snapshot")
                ToolTip.visible: page.tight && hovered && !snapshotMenu.visible
                ToolTip.delay: 500
                // (near the right edge: under it, on its right edge)
                onClicked: snapshotMenu.popupBelow(snapshotButton, true)

                ActionMenu {
                    id: snapshotMenu
                    readonly property var scenes: Core.functions.filter(f => f.type === "Scene")
                    // the static scenes that exist (the FX stay out: a
                    // static scene has none)
                    ActionMenu {
                        id: intoScene
                        title: qsTr("Save the edits into a scene")
                        glyph: Theme.iconSave
                        enabled: Core.programmer.hasValues && snapshotMenu.scenes.length > 0
                        Instantiator {
                            model: snapshotMenu.scenes
                            delegate: ActionMenuItem {
                                required property var modelData
                                text: modelData.name
                                onTriggered: page.askMerge(modelData)
                            }
                            onObjectAdded: (index, object) => intoScene.insertItem(index, object)
                            onObjectRemoved: (index, object) => intoScene.removeItem(object)
                        }
                    }
                    // (the glyph of Snapshot: what the lights show now)
                    ActionMenuItem {
                        text: qsTr("Everything on stage into a new scene…")
                        glyph: Theme.iconCopy
                        onTriggered: recordDialog.openFor(true)
                    }
                    ActionMenuItem {
                        text: qsTr("Only the edits into a new scene…")
                        glyph: Theme.iconPen
                        // (the FX too: they make an FX scene)
                        enabled: page.hasContent
                        onTriggered: recordDialog.openFor(false, true)
                    }
                }
            }
            AppButton {
                objectName: "updatePlaying"
                text: page.tight ? "" : qsTr("Update…")
                iconGlyph: Theme.iconSave
                enabled: page.hasContent
                ToolTip.text: Theme.labelled(page.tight ? qsTr("Update…") : "",
                                             qsTr("Put what you changed into the scenes, the cues and the palettes that are playing"))
                ToolTip.visible: hovered
                ToolTip.delay: 500
                onClicked: updateDialog.ask()
            }
            AppButton {
                text: qsTr("Record…")
                iconGlyph: Theme.iconRecord
                ToolTip.text: qsTr("Record the programmer into a new scene, a new cuelist or a cue of a cuelist")
                ToolTip.visible: hovered
                ToolTip.delay: 500
                accentColor: Theme.danger
                primary: true
                enabled: page.hasContent
                onClicked: recordDialog.openFor(false)
            }
        }

        // the cue loaded from a cuelist: update it when the changes are done
        Rectangle {
            Layout.fillWidth: true
            visible: page.editing.id !== undefined
            implicitHeight: 40
            radius: Theme.radius
            color: Qt.alpha(Theme.functionColor("Cuelist"), 0.12)
            border.color: Qt.alpha(Theme.functionColor("Cuelist"), 0.6)

            RowLayout {
                anchors { fill: parent; leftMargin: 12; rightMargin: 6 }
                spacing: 8
                IconLabel { icon: Theme.iconPen; size: 13; color: Theme.functionColor("Cuelist") }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Editing cue %1 of “%2”").arg(page.editing.number + (page.editing.name ? " · " + page.editing.name : "")).arg(page.editingList)
                          + "  ·  " + (page.editing.tracked ? qsTr("loaded with what it tracks") : qsTr("loaded with its changes only"))
                    color: Theme.text
                    elide: Text.ElideRight
                }
                AppButton {
                    id: editUpdateButton
                    text: qsTr("Update") + " ▾"
                    iconGlyph: Theme.iconSave
                    implicitHeight: 30
                    primary: true
                    accentColor: Theme.functionColor("Cuelist")
                    enabled: page.hasContent
                    // (at the right end of the bar: under it, on its right edge)
                    onClicked: editUpdateMenu.popupBelow(editUpdateButton, true)
                    // both an Update, with the glyph of its button
                    ActionMenu {
                        id: editUpdateMenu
                        ActionMenuItem {
                            text: qsTr("Update cue %1 (the next cues follow)").arg(page.editing.number || "")
                            glyph: Theme.iconSave
                            onTriggered: page.updateEditing(false)
                        }
                        ActionMenuItem {
                            text: qsTr("Only this cue (the next cues keep their look)")
                            glyph: Theme.iconSave
                            onTriggered: page.updateEditing(true)
                        }
                        ActionMenuItem {
                            text: qsTr("Only some attributes…")
                            glyph: Theme.iconSave
                            onTriggered: partsDialog.ask(qsTr("Update cue %1").arg(page.editing.number || ""),
                                                         qsTr("Only what the programmer holds of these goes into the cue (the next cues follow)."),
                                                         qsTr("Update"), Core.programmer.heldParts(), (parts) => page.updateEditing(false, parts))
                        }
                    }
                }
                AppButton {
                    iconGlyph: Theme.iconClose
                    flat: true
                    implicitHeight: 30
                    ToolTip.text: qsTr("Stop editing the cue (the programmer keeps its values)")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: Core.cuelists.stopEditing()
                }
            }
        }

        // the command line of a console
        CommandBar {
            id: commandBar
            Layout.fillWidth: true
        }

        RowLayout {
            id: columns
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // fixtures
            Panel {
                id: fixturesPanel
                readonly property bool planChosen: Core.settings.programPlan
                // (while its edge is dragged; kept when it is let go)
                property int planWidth: Core.settings.programPlanWidth
                readonly property bool planView: planChosen || page.planPage
                // (the groups isolate on the plan only: back to the tiles,
                // every fixture can be picked again)
                onPlanViewChanged: if (!planView) Core.programmer.endIsolation(); else Core.patch.autoLayout(false)

                Layout.fillWidth: page.planPage
                // (the controls beside it keep their room)
                Layout.preferredWidth: planView ? Math.max(380, Math.min(planWidth, columns.width - 460)) : 380
                Layout.fillHeight: true
                title: qsTr("Fixtures (%1 selected)").arg(Core.programmer.selection.length)
                headerItems: [
                    AppButton { iconGlyph: Theme.iconGrid; flat: true; highlighted: fixturesPanel.planView; implicitHeight: 28; visible: !page.planPage
                                ToolTip.text: qsTr("2D plan"); ToolTip.visible: hovered
                                onClicked: Core.settings.programPlan = !fixturesPanel.planChosen },
                    AppButton { text: qsTr("All"); flat: true; implicitHeight: 28; onClicked: Core.programmer.selectAll() },
                    AppButton { text: qsTr("None"); flat: true; implicitHeight: 28; onClicked: Core.programmer.clearSelection() }
                ]

                ColumnLayout {
                    anchors { fill: parent; margins: 8 }
                    spacing: 8

                    // selection tools, following the 2D plan left to right.
                    // «Sumar» and «Quitar» first: on a touch screen there is
                    // no Ctrl to hold (on until pressed again, never kept)
                    Flow {
                        Layout.fillWidth: true
                        spacing: 4
                        AppButton {
                            text: fixturesPanel.planView && !page.narrow ? qsTr("Add") : ""
                            iconGlyph: Theme.iconPlus
                            implicitHeight: 26
                            flat: Core.programmer.pickMode !== "add"
                            highlighted: Core.programmer.pickMode === "add"
                            Accessible.name: qsTr("Add")
                            ToolTip.text: Theme.labelled(fixturesPanel.planView && !page.narrow ? "" : qsTr("Add"),
                                                         qsTr("While on, a click adds the fixture to the selection or takes it out, and what you draw on the plan is added (as with Ctrl)"))
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                            onClicked: Core.programmer.pickMode = Core.programmer.pickMode === "add" ? "" : "add"
                        }
                        AppButton {
                            text: fixturesPanel.planView && !page.narrow ? qsTr("Remove") : ""
                            iconGlyph: Theme.iconMinus
                            implicitHeight: 26
                            flat: Core.programmer.pickMode !== "remove"
                            highlighted: Core.programmer.pickMode === "remove"
                            Accessible.name: qsTr("Remove")
                            ToolTip.text: Theme.labelled(fixturesPanel.planView && !page.narrow ? "" : qsTr("Remove"),
                                                         qsTr("While on, what you click or draw leaves the selection (as with Alt)"))
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                            onClicked: Core.programmer.pickMode = Core.programmer.pickMode === "remove" ? "" : "remove"
                        }
                        Rectangle { width: 1; height: 26; color: Theme.border }
                        AppButton { text: qsTr("Invert"); implicitHeight: 26; flat: true; onClicked: Core.programmer.invertSelection() }
                        AppButton { text: "½"; implicitHeight: 26; flat: true; ToolTip.text: qsTr("One of every two"); ToolTip.visible: hovered; onClicked: Core.programmer.selectEvery(2) }
                        AppButton { text: "⅓"; implicitHeight: 26; flat: true; ToolTip.text: qsTr("One of every three"); ToolTip.visible: hovered; onClicked: Core.programmer.selectEvery(3) }
                        AppButton { text: "¼"; implicitHeight: 26; flat: true; ToolTip.text: qsTr("One of every four"); ToolTip.visible: hovered; onClicked: Core.programmer.selectEvery(4) }
                        AppButton { text: "◀"; implicitHeight: 26; flat: true; ToolTip.text: qsTr("Shift the selection left"); ToolTip.visible: hovered; onClicked: Core.programmer.shiftSelection(-1) }
                        AppButton { text: "▶"; implicitHeight: 26; flat: true; ToolTip.text: qsTr("Shift the selection right"); ToolTip.visible: hovered; onClicked: Core.programmer.shiftSelection(1) }
                        // «Orden» (the same fixtures in another order: the
                        // order of the FX and the fans) and «Patrones»
                        AppButton {
                            id: selectionButton
                            text: qsTr("Selection") + " ▾"
                            implicitHeight: 26
                            flat: true
                            onClicked: selectionMenu.popupBelow(selectionButton)
                            ActionMenu {
                                id: selectionMenu
                                ActionMenuItem {
                                    text: qsTr("Previous selection")
                                    glyph: Theme.iconUndo
                                    enabled: Core.programmer.selectionTrail.back > 0
                                    onTriggered: Core.programmer.selectionBack()
                                }
                                ActionMenuItem {
                                    text: qsTr("Next selection")
                                    glyph: Theme.iconRedo
                                    enabled: Core.programmer.selectionTrail.forward > 0
                                    onTriggered: Core.programmer.selectionForward()
                                }
                                MenuSection {}
                                // as the plan reads; «Sumar» and «Quitar» count
                                ActionMenu {
                                    id: typesMenu
                                    title: qsTr("By type")
                                    glyph: Theme.iconLayers
                                    enabled: page.typeSets.length > 0
                                    Instantiator {
                                        model: page.typeSets
                                        delegate: ActionMenuItem {
                                            required property var modelData
                                            text: modelData.text
                                            glyph: Theme.kindIcon(modelData.kind)
                                            glyphColor: Theme.fixtureTypeColor(modelData.colorIndex)
                                            hint: String(modelData.ids.length)
                                            onTriggered: page.pick(Core.patch.planOrder(modelData.ids, false, true, true, programPlan.front === true),
                                                                   Core.programmer.pickMode || "replace")
                                        }
                                        onObjectAdded: (index, object) => typesMenu.insertItem(index, object)
                                        onObjectRemoved: (index, object) => typesMenu.removeItem(object)
                                    }
                                }
                                ActionMenu {
                                    title: qsTr("Order")
                                    glyph: Theme.iconPriority
                                    enabled: Core.programmer.selection.length > 1
                                    ActionMenuItem { text: qsTr("Reverse"); glyph: Theme.iconRotate; onTriggered: Core.programmer.orderSelection("reverse") }
                                    MenuSection {}
                                    ActionMenuItem { text: qsTr("Left to right"); glyph: Theme.iconChevronRight; onTriggered: Core.programmer.orderSelection("leftRight") }
                                    ActionMenuItem { text: qsTr("Right to left"); glyph: Theme.iconChevronLeft; onTriggered: Core.programmer.orderSelection("rightLeft") }
                                    ActionMenuItem { text: qsTr("Back to front"); glyph: Theme.iconChevronDown; onTriggered: Core.programmer.orderSelection("backFront") }
                                    ActionMenuItem { text: qsTr("Front to back"); glyph: Theme.iconChevronUp; onTriggered: Core.programmer.orderSelection("frontBack") }
                                    ActionMenuItem { text: qsTr("From the ends to the middle"); glyph: Theme.iconCompress; onTriggered: Core.programmer.orderSelection("outsideIn") }
                                    ActionMenuItem { text: qsTr("From the middle to the ends"); glyph: Theme.iconExpand; onTriggered: Core.programmer.orderSelection("insideOut") }
                                    MenuSection {}
                                    ActionMenuItem { text: qsTr("By number"); onTriggered: Core.programmer.orderSelection("number") }
                                }
                                ActionMenu {
                                    title: qsTr("Patterns")
                                    glyph: Theme.iconGrid
                                    ActionMenuItem { text: qsTr("One of every two"); mark: "½"; onTriggered: Core.programmer.selectEvery(2) }
                                    ActionMenuItem { text: qsTr("One of every three"); mark: "⅓"; onTriggered: Core.programmer.selectEvery(3) }
                                    ActionMenuItem { text: qsTr("One of every four"); mark: "¼"; onTriggered: Core.programmer.selectEvery(4) }
                                    MenuSection {}
                                    ActionMenuItem { text: qsTr("Odd (1st, 3rd…)"); onTriggered: Core.programmer.selectPattern("odd") }
                                    ActionMenuItem { text: qsTr("Even (2nd, 4th…)"); onTriggered: Core.programmer.selectPattern("even") }
                                    ActionMenuItem { text: qsTr("First half"); onTriggered: Core.programmer.selectPattern("firstHalf") }
                                    ActionMenuItem { text: qsTr("Second half"); onTriggered: Core.programmer.selectPattern("secondHalf") }
                                }
                                MenuSection {}
                                ActionMenuItem {
                                    text: qsTr("Save as a group…")
                                    glyph: Theme.iconSave
                                    // (the groups are of the Patch: with its password, not from here)
                                    enabled: Core.programmer.selection.length > 0 && Core.settings.lockedScreens.indexOf("setup") < 0
                                    onTriggered: groupPrompt.ask(qsTr("New fixture group"), "",
                                                                 (name) => Core.patch.createGroup(name, Core.programmer.selection))
                                }
                            }
                        }
                    }

                    // fixture groups: click selects, ctrl+click adds (with the
                    // plan in sight, a click isolates the group there too: see
                    // page.clickGroup). Many groups keep to three rows that
                    // scroll ("All the groups" opens them, up to half the
                    // panel): the fixtures stay in sight
                    Item {
                        id: groupsBox
                        readonly property real collapsedHeight: 3 * 28 + 2 * groupsFlow.spacing
                        readonly property bool overflows: groupsFlow.implicitHeight > collapsedHeight + 1
                        property bool expanded: false
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(groupsFlow.implicitHeight,
                                                         expanded ? Math.max(collapsedHeight, fixturesPanel.height / 2) : collapsedHeight)
                        visible: Core.patch.groups.length > 0

                        Flickable {
                            id: groupsFlick
                            anchors.fill: parent
                            clip: true
                            contentHeight: groupsFlow.implicitHeight
                            interactive: contentHeight > height + 1
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: AppScrollBar {}

                            Flow {
                                id: groupsFlow
                                // (room for the scroll bar)
                                width: groupsFlick.width - 8
                                spacing: 6
                                Repeater {
                                    model: Core.patch.groups
                                    delegate: Rectangle {
                                        required property var modelData
                                        required property int index
                                        readonly property bool allSelected: modelData.fixtures.length > 0 &&
                                            modelData.fixtures.every(id => Core.programmer.selection.indexOf(id) >= 0)
                                        // alone on the plan (the others locked): a thick
                                        // edge and a ring inside, the width never changes
                                        readonly property bool isolated: fixturesPanel.planView &&
                                            Core.programmer.isolatedGroups.indexOf(modelData.id) >= 0
                                        width: chipText.implicitWidth + 20
                                        height: 28
                                        radius: 14
                                        color: allSelected ? Theme.accentFill
                                             : isolated ? Qt.alpha(Theme.accent, 0.15)
                                             : (chipMouse.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised)
                                        border.color: isolated ? Theme.accent : allSelected ? Theme.accentFill : Theme.border
                                        border.width: isolated ? 2 : 1
                                        Rectangle {
                                            anchors { fill: parent; margins: 3 }
                                            visible: parent.isolated
                                            radius: height / 2
                                            color: "transparent"
                                            border.width: 1
                                            border.color: parent.allSelected ? Theme.accentText : Theme.accent
                                            opacity: 0.6
                                        }
                                        Text {
                                            id: chipText
                                            anchors.centerIn: parent
                                            text: modelData.name
                                            color: parent.allSelected ? Theme.accentText : Theme.text
                                            font.pixelSize: Theme.fontSmall
                                            font.weight: Font.DemiBold
                                        }
                                        MouseArea {
                                            id: chipMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            ToolTip.visible: containsMouse
                                            ToolTip.delay: 700
                                            // (with the plan in sight a click isolates: what it does, said)
                                            ToolTip.text: (!fixturesPanel.planView ? ""
                                                           : parent.isolated
                                                           ? qsTr("Click again or Esc: unlock the other fixtures. Ctrl+click: select all of this group") + "\n"
                                                           : Core.programmer.isolatedGroups.length > 0
                                                           ? qsTr("Click: this group alone on the plan instead. Ctrl+click: this group on the plan too, its fixtures added to the selection") + "\n"
                                                           : qsTr("Click: this group alone on the plan and selected, the other fixtures locked. Ctrl+click: add its fixtures to the selection") + "\n")
                                                          + qsTr("GROUP %1 in the command line").arg(parent.index + 1)
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: (ev) => page.clickGroup(modelData, ev.modifiers)
                                        }
                                    }
                                }
                                // the selections of the groups: their own order
                                Repeater {
                                    model: Core.patch.selections
                                    delegate: Rectangle {
                                        required property var modelData
                                        readonly property bool active: JSON.stringify(Core.programmer.selection) === JSON.stringify(modelData.fixtures)
                                        width: selectionText.implicitWidth + 34
                                        height: 28
                                        radius: 14
                                        color: active ? Theme.accentFill : (selectionMouse.containsMouse ? Theme.surfaceHover : "transparent")
                                        border.color: active ? Theme.accentFill : Theme.border
                                        IconLabel {
                                            anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter }
                                            icon: Theme.iconSelect
                                            size: 10
                                            color: parent.active ? Theme.accentText : Theme.textDim
                                        }
                                        Text {
                                            id: selectionText
                                            anchors { left: parent.left; leftMargin: 24; verticalCenter: parent.verticalCenter }
                                            text: modelData.name
                                            color: parent.active ? Theme.accentText : Theme.text
                                            font.pixelSize: Theme.fontSmall
                                        }
                                        MouseArea {
                                            id: selectionMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: (ev) => page.clickSelection(modelData, ev.modifiers)
                                        }
                                    }
                                }
                            }
                        }
                    }
                    AppButton {
                        Layout.alignment: Qt.AlignRight
                        Layout.topMargin: -4
                        visible: groupsBox.visible && groupsBox.overflows
                        flat: true
                        implicitHeight: 22
                        text: groupsBox.expanded ? qsTr("Fewer") : qsTr("All the groups (%1)").arg(Core.patch.groups.length)
                        iconGlyph: groupsBox.expanded ? Theme.iconChevronUp : Theme.iconChevronDown
                        onClicked: {
                            groupsBox.expanded = !groupsBox.expanded
                            groupsFlick.contentY = 0
                        }
                    }

                    // the tools of the plan: what a drag draws, and the labels
                    RowLayout {
                        Layout.fillWidth: true
                        visible: fixturesPanel.planView
                        spacing: 4
                        PlanPickTools {
                            tool: page.pickTool
                            compact: page.narrow
                            onPicked: (tool) => page.pickTool = tool
                        }
                        Item { Layout.fillWidth: true }
                        AppButton {
                            id: labelsButton
                            text: page.narrow ? "" : qsTr("Labels")
                            iconGlyph: Theme.iconTag
                            implicitHeight: 28
                            flat: true
                            Accessible.name: qsTr("Labels")
                            ToolTip.text: Theme.labelled(page.narrow ? qsTr("Labels") : "", qsTr("What the plan says under each fixture"))
                            ToolTip.visible: hovered && !labelsMenu.visible
                            ToolTip.delay: 500
                            onClicked: labelsMenu.popupBelow(labelsButton, true)
                            PlanLabelsMenu {
                                id: labelsMenu
                                current: Core.settings.planLabelsProgram
                                onChosen: (labels) => Core.settings.planLabelsProgram = labels
                            }
                        }
                    }

                    StagePlan {
                        id: programPlan
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        visible: fixturesPanel.planView
                        live: true
                        programmed: Core.programmer.blind
                        fixtures: Core.patch.fixtures
                        selection: Core.programmer.selection
                        marked: Core.programmer.stepFixtures
                        heldIds: Core.programmer.heldFixtures
                        // groups isolated: the other fixtures locked, as on the plan of the Patch
                        lockedIds: page.lockedIds
                        lockGroups: page.isolatedNames
                        lockTotal: Core.programmer.isolatedFixtures.length
                        onUnlockRequested: Core.programmer.endIsolation()
                        // picked once a click or a gesture is done; a tap near a
                        // fixture picks it (to empty the selection: «None»)
                        pickTool: page.pickTool
                        pickMode: Core.programmer.pickMode
                        nearPick: true
                        labels: Core.settings.planLabelsProgram
                        onPickRequested: (ids, mode) => page.pick(ids, mode)
                        onContextRequested: (id, x, y) => page.openFixtureMenu(id, programPlan, x, y)
                        onPickModeOffRequested: Core.programmer.pickMode = ""
                    }

                    GridView {
                        id: fixtureGrid
                        objectName: "programFixtures"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        visible: !fixturesPanel.planView
                        clip: true
                        cellWidth: width / 3
                        cellHeight: 70
                        model: Core.patch.fixtures
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: AppScrollBar {}

                        // NEXT and PREV: the fixture they go to, in sight
                        Connections {
                            target: Core.programmer
                            function onSelectionChanged() {
                                if (!Core.programmer.stepping.active || Core.programmer.selection.length !== 1)
                                    return
                                const id = Core.programmer.selection[0]
                                fixtureGrid.positionViewAtIndex(Core.patch.fixtures.findIndex(f => f.id === id), GridView.Contain)
                            }
                        }

                        /** The fixture clicked last: Shift+click selects from it */
                        property int anchorId: -1
                        /** Alone: only it; Ctrl or «Sumar»: toggles it; Alt or
                         *  «Quitar»: takes it out; Shift: every fixture from
                         *  the last one clicked (in that direction: the order
                         *  of the selection), with Ctrl or «Sumar» added, with
                         *  Alt or «Quitar» taken out */
                        function clickFixture(id, modifiers) {
                            const mode = Pick.modeOf(modifiers & ~Qt.ShiftModifier, Core.programmer.pickMode, true)
                            const order = Core.patch.fixtures.map(f => f.id)
                            const from = order.indexOf(anchorId)
                            const to = order.indexOf(id)
                            if ((modifiers & Qt.ShiftModifier) && from >= 0 && to >= 0) {
                                let range = order.slice(Math.min(from, to), Math.max(from, to) + 1)
                                if (to < from)
                                    range.reverse()
                                page.pick(range, mode === "toggle" ? "add" : mode)
                                return
                            }
                            page.pick([id], mode)
                            anchorId = id
                        }

                        delegate: Item {
                            required property var modelData
                            required property int index
                            objectName: "programFixture" + index
                            width: fixtureGrid.cellWidth
                            height: fixtureGrid.cellHeight

                            FixtureTile {
                                anchors { fill: parent; margins: 3 }
                                name: modelData.name
                                // (its maker and model; a generic one: its kind says it)
                                type: modelData.manufacturer.length > 0 ? modelData.manufacturer + " " + modelData.model
                                                                         : modelData.kind ? "" : modelData.type
                                kind: modelData.kind || ""
                                colorIndex: modelData.colorIndex === undefined ? -1 : modelData.colorIndex
                                number: modelData.number || 0
                                address: (modelData.universe + 1) + "." + modelData.address
                                order: Core.programmer.selection.indexOf(modelData.id) + 1
                                selected: order > 0
                                onClicked: (modifiers) => fixtureGrid.clickFixture(modelData.id, modifiers)
                            }
                        }

                        Text {
                            anchors.centerIn: parent
                            width: parent.width - 40
                            visible: fixtureGrid.count === 0
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            text: qsTr("No fixtures patched yet.\nAdd some on the Patch page.")
                            color: Theme.textDim
                        }
                    }
                }
            }

            // the edge of the plan, between the two: dragged, how wide it is
            MouseArea {
                visible: fixturesPanel.planView && !page.planPage
                Layout.fillHeight: true
                Layout.preferredWidth: 12
                Layout.leftMargin: -12
                Layout.rightMargin: -12
                hoverEnabled: true
                cursorShape: Qt.SplitHCursor
                preventStealing: true
                property real grip: 0
                onPressed: (ev) => grip = ev.x
                onPositionChanged: (ev) => {
                    if (pressed && !isNaN(grip))
                        fixturesPanel.planWidth = Math.max(380, Math.min(fixturesPanel.width + ev.x - grip, columns.width - 460))
                }
                onReleased: Core.settings.programPlanWidth = fixturesPanel.planWidth
                onCanceled: fixturesPanel.planWidth = Core.settings.programPlanWidth
                // (the edge leaves the pointer: that press drags no more)
                onDoubleClicked: {
                    grip = NaN
                    Core.settings.programPlanWidth = fixturesPanel.planWidth = 520
                }
                Rectangle {
                    anchors.centerIn: parent
                    width: 4
                    height: 48
                    radius: 2
                    color: parent.containsMouse || parent.pressed ? Theme.accent : Theme.borderStrong
                }
            }

            ColumnLayout {
                visible: !page.planPage
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 12

                // quick controls
                Panel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 252
                    // the FX need the room
                    visible: channelsPanel.view !== "fx"
                    title: qsTr("Quick")
                    enabled: Core.programmer.selection.length > 0
                    opacity: enabled ? 1 : 0.5

                    RowLayout {
                        anchors { fill: parent; margins: 12 }
                        spacing: 18

                        // dimmer
                        ColumnLayout {
                            Layout.fillHeight: true
                            spacing: 6
                            Text { text: qsTr("Dimmer"); color: Theme.textDim; font.pixelSize: Theme.fontSmall; font.weight: Font.Bold }
                            RowLayout {
                                Layout.fillHeight: true
                                spacing: 8
                                VFader {
                                    id: dimmerFader
                                    Layout.fillHeight: true
                                    fillColor: Theme.text
                                    onUserMoved: (v) => Core.programmer.setDimmer(v)
                                    // the dimmer the selection has in the programmer (also
                                    // from the command line or a palette), but not while dragged
                                    function follow() {
                                        const ch = Core.programmer.channels.find(c => c.key === "dimmer")
                                        if (ch !== undefined && !pressed)
                                            value = ch.value
                                    }
                                    Component.onCompleted: follow()
                                    Connections {
                                        target: Core.programmer
                                        function onChannelsChanged() { dimmerFader.follow() }
                                        function onValuesChanged() { dimmerFader.follow() }
                                    }
                                }
                                Column {
                                    Layout.alignment: Qt.AlignTop
                                    spacing: 4
                                    Repeater {
                                        model: [100, 75, 50, 25, 0]
                                        AppButton {
                                            required property int modelData
                                            width: 58
                                            implicitHeight: 26
                                            text: modelData + "%"
                                            onClicked: {
                                                dimmerFader.value = Math.round(modelData * 2.55)
                                                Core.programmer.setDimmer(Math.round(modelData * 2.55), true)
                                            }
                                        }
                                    }
                                }
                            }
                            Text {
                                text: Math.round(dimmerFader.value * 100 / 255) + "%"
                                color: Theme.text
                                font.family: Theme.monoFamily
                                font.pixelSize: Theme.fontSmall
                            }
                        }

                        Rectangle { Layout.fillHeight: true; Layout.preferredWidth: 1; color: Theme.border }

                        // colour
                        ColumnLayout {
                            id: colourColumn
                            Layout.fillWidth: true
                            // its width doesn't follow the swatches: they follow it (narrower in a small window)
                            Layout.preferredWidth: 8 * 42 - 6
                            Layout.minimumWidth: 8 * 26 - 6
                            Layout.fillHeight: true
                            spacing: 8
                            Text { text: qsTr("Colour"); color: Theme.textDim; font.pixelSize: Theme.fontSmall; font.weight: Font.Bold }

                            Grid {
                                columns: 8
                                spacing: 6
                                Repeater {
                                    model: page.swatches
                                    Rectangle {
                                        required property string modelData
                                        width: Math.max(20, Math.min(36, Math.floor((colourColumn.width - 7 * 6) / 8))); height: 30; radius: 6
                                        color: modelData
                                        opacity: Theme.lightLevel
                                        border.color: swatchMouse.containsMouse ? Theme.text : Theme.edgeFor(modelData)
                                        border.width: swatchMouse.containsMouse ? 2 : 1
                                        MouseArea {
                                            id: swatchMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: Core.programmer.setColor(modelData, true)
                                        }
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10
                                // both bars show the colour of the selection (white has no hue: the one it was)
                                readonly property var colour: Core.programmer.colour
                                onColourChanged: {
                                    if (!colour.available || hueSlider.pressed || satSlider.pressed)
                                        return
                                    if (colour.hue >= 0)
                                        hueSlider.value = colour.hue
                                    satSlider.value = colour.saturation
                                }
                                Text { id: hueLabel; Layout.preferredWidth: Math.max(34, hueLabel.implicitWidth, satLabel.implicitWidth); text: qsTr("Hue"); color: Theme.textFaint; font.pixelSize: Theme.fontSmall }
                                HSlider {
                                    id: hueSlider
                                    objectName: "hueSlider"
                                    Layout.fillWidth: true
                                    from: 0; to: 1
                                    opacity: Theme.lightLevel
                                    trackGradient: Gradient {
                                        orientation: Gradient.Horizontal
                                        GradientStop { position: 0.0; color: "#ff0000" }
                                        GradientStop { position: 0.17; color: "#ffff00" }
                                        GradientStop { position: 0.33; color: "#00ff00" }
                                        GradientStop { position: 0.5; color: "#00ffff" }
                                        GradientStop { position: 0.67; color: "#0000ff" }
                                        GradientStop { position: 0.83; color: "#ff00ff" }
                                        GradientStop { position: 1.0; color: "#ff0000" }
                                    }
                                    onMoved: Core.programmer.setColor(Qt.hsva(value, satSlider.value, 1, 1))
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10
                                Text { id: satLabel; Layout.preferredWidth: Math.max(34, hueLabel.implicitWidth, satLabel.implicitWidth); text: qsTr("Sat"); color: Theme.textFaint; font.pixelSize: Theme.fontSmall }
                                HSlider {
                                    id: satSlider
                                    objectName: "satSlider"
                                    Layout.fillWidth: true
                                    from: 0; to: 1; value: 1
                                    resetValue: 1
                                    fillColor: Theme.category(Qt.hsva(hueSlider.value, 1, 1, 1))
                                    onMoved: Core.programmer.setColor(Qt.hsva(hueSlider.value, value, 1, 1))
                                }
                            }
                        }
                    }
                }

                // features by tabs, or every channel as a fader
                Panel {
                    id: channelsPanel
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    /** "features", "faders", "palettes" or "fx" (FX on the parameters) */
                    property string view: page.startFx ? "fx" : page.startPalettes ? "palettes" : "features"
                    readonly property bool faders: view === "faders"
                    title: view === "fx" ? qsTr("FX") : view === "palettes" ? qsTr("Palettes") : faders ? qsTr("Faders") : qsTr("Features")
                    headerItems: [
                        AppButton {
                            text: qsTr("Features")
                            implicitHeight: 26
                            highlighted: channelsPanel.view === "features"
                            onClicked: channelsPanel.view = "features"
                        },
                        AppButton {
                            text: qsTr("Faders")
                            implicitHeight: 26
                            highlighted: channelsPanel.view === "faders"
                            onClicked: channelsPanel.view = "faders"
                        },
                        AppButton {
                            text: qsTr("Palettes")
                            iconGlyph: Theme.iconPalette
                            implicitHeight: 26
                            highlighted: channelsPanel.view === "palettes"
                            ToolTip.text: qsTr("Position, colour, beam and intensity palettes: the scenes follow them when they change"); ToolTip.visible: hovered
                            onClicked: channelsPanel.view = "palettes"
                        },
                        AppButton {
                            text: qsTr("FX")
                            iconGlyph: Theme.iconWand
                            implicitHeight: 26
                            highlighted: channelsPanel.view === "fx"
                            ToolTip.text: qsTr("Effects on the parameters of the selection"); ToolTip.visible: hovered
                            onClicked: channelsPanel.view = "fx"
                        }
                    ]

                    FeaturesView {
                        anchors { fill: parent; margins: 8 }
                        visible: channelsPanel.view === "features"
                        channelKeys: page.channelKeys
                        channelMap: page.channelMap
                    }

                    FxPanel {
                        id: fxPanel
                        anchors { fill: parent; margins: 8 }
                        visible: channelsPanel.view === "fx"
                        onMessage: (text, isError) => page.message(text, isError)
                        // (FX ola B: a macro clicked, the search emptied or
                        // hidden: typing on the page goes to the command line)
                        onKeyboardBack: if (page.visible) commandBar.focusLine()
                    }

                    PalettesView {
                        anchors { fill: parent; margins: 8 }
                        visible: channelsPanel.view === "palettes"
                    }

                    ListView {
                        id: channelList
                        visible: channelsPanel.faders
                        anchors { fill: parent; margins: 8 }
                        orientation: ListView.Horizontal
                        spacing: 6
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        model: page.channelKeys
                        ScrollBar.horizontal: AppScrollBar {}
                        SideWheel { scrolls: channelList }

                        delegate: ChannelFader {
                            required property string modelData
                            height: channelList.height - 14
                            channel: page.channelMap[modelData] || ({})
                        }

                        Text {
                            anchors.centerIn: parent
                            visible: channelList.count === 0
                            text: qsTr("Select one or more fixtures to see their channels")
                            color: Theme.textDim
                        }
                    }
                }
            }
        }
    }

    PartsDialog { id: partsDialog }
    function askMerge(scene) {
        confirm.ask(qsTr("Save the edits into “%1”?").arg(scene.name),
                    qsTr("The values of the programmer replace the ones the scene has. It can't be undone."),
                    qsTr("Save"), () => Core.programmer.mergeIntoScene(scene.id))
    }
    ConfirmDialog { id: confirm }
    TextPrompt { id: groupPrompt }
    LiveUpdateDialog {
        id: updateDialog
        onUpdated: (text) => page.message(text, false)
    }
    RecordDialog {
        id: recordDialog
        onRecorded: (text) => page.message(text, false)
    }

    // the menu of a fixture of the plan (a right click on it, a finger held
    // on it): it alone, out of the selection, those of its type, its groups
    // (page.openFixtureMenu fills it)
    ActionMenu {
        id: fixtureMenu

        /** The fixture (as Core.patch.fixtures has it) */
        property var fixture: ({ id: -1, name: "", number: 0, universe: 0, address: 0, kind: "",
                                 colorIndex: -1, manufacturer: "", model: "", type: "" })
        /** The groups that hold it (Core.patch.groups) */
        property var groups: []
        /** Those of its type that aren't locked, as the plan reads */
        property var sameType: []

        MenuHeader {
            glyph: Theme.kindIcon(fixtureMenu.fixture.kind)
            glyphColor: Theme.fixtureTypeColor(fixtureMenu.fixture.colorIndex)
            ringColor: fixtureMenu.fixture.colorIndex >= 0 ? Theme.fixtureTypeColor(fixtureMenu.fixture.colorIndex) : Theme.border
            number: fixtureMenu.fixture.number > 0 ? String(fixtureMenu.fixture.number) : ""
            title: fixtureMenu.fixture.name
            detail: (fixtureMenu.fixture.universe + 1) + " . " + fixtureMenu.fixture.address
            subtitle: fixtureMenu.fixture.manufacturer.length > 0
                      ? fixtureMenu.fixture.manufacturer + " — " + fixtureMenu.fixture.model : fixtureMenu.fixture.type
        }
        ActionMenuItem {
            text: qsTr("Only this one")
            glyph: Theme.iconSelect
            onTriggered: Core.programmer.selectFixtures([fixtureMenu.fixture.id], false)
        }
        ActionMenuItem {
            text: qsTr("Take out of the selection")
            glyph: Theme.iconMinus
            enabled: Core.programmer.selection.indexOf(fixtureMenu.fixture.id) >= 0
            onTriggered: Core.programmer.deselect([fixtureMenu.fixture.id])
        }
        ActionMenuItem {
            text: qsTr("Those of its type")
            glyph: Theme.kindIcon(fixtureMenu.fixture.kind)
            glyphColor: Theme.fixtureTypeColor(fixtureMenu.fixture.colorIndex)
            hint: String(fixtureMenu.sameType.length)
            tip: qsTr("Every fixture of its model, numbered as the plan reads (the back row first)")
            onTriggered: Core.programmer.selectFixtures(fixtureMenu.sameType, false)
        }
        MenuSection {}
        // its groups: all of one selected (in its order), or one alone on
        // the plan (the others locked, as a click on the group does)
        ActionMenu {
            id: fixtureGroupsMenu
            title: qsTr("Its group")
            glyph: Theme.iconLayers
            enabled: fixtureMenu.groups.length > 0
            Instantiator {
                model: fixtureMenu.groups
                delegate: ActionMenuItem {
                    required property var modelData
                    // (with groups isolated: only its fixtures inside, the
                    // isolation as it was)
                    readonly property var ids: modelData.fixtures.filter(fid => page.lockedIds[fid] !== true)
                    text: modelData.name
                    hint: String(ids.length)
                    onTriggered: Core.programmer.selectFixtures(ids, false)
                }
                onObjectAdded: (index, object) => fixtureGroupsMenu.insertItem(index, object)
                onObjectRemoved: (index, object) => fixtureGroupsMenu.removeItem(object)
            }
        }
        ActionMenu {
            id: fixtureIsolateMenu
            title: qsTr("Isolate its group")
            glyph: Theme.iconLock
            enabled: fixtureMenu.groups.length > 0
            Instantiator {
                model: fixtureMenu.groups
                delegate: ActionMenuItem {
                    required property var modelData
                    text: modelData.name
                    hint: String(modelData.fixtures.length)
                    selected: Core.programmer.isolatedGroups.indexOf(modelData.id) >= 0
                    onTriggered: Core.programmer.isolateGroup(modelData.id, false)
                }
                onObjectAdded: (index, object) => fixtureIsolateMenu.insertItem(index, object)
                onObjectRemoved: (index, object) => fixtureIsolateMenu.removeItem(object)
            }
        }
    }
}
