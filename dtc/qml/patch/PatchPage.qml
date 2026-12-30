/*
  DMX Total Control
  PatchPage.qml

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
import "../components/planpick.js" as Pick
import "patchsearch.js" as Search

/**
 * Patch: the fixtures of the rig, as a list or placed on a 2D stage plan,
 * plus the fixture groups.
 */
Item {
    id: page

    property var selectedIds: []
    property bool groupByType: true
    // "list", "grid" (channels of a universe) or "plan"
    property string view: "list"
    readonly property bool planView: view === "plan"
    /** A narrow page (a small screen): the list without the fixture column
        (the type is in the headers of the groups) */
    readonly property bool compact: width < 1200
    /** The toolbar with its labels needs this much (measured while it shows
        them): when it doesn't fit (a small screen, a longer language), icons alone */
    property real toolbarFullWidth: 0
    readonly property bool toolbarCompact: compact || toolbarFullWidth > toolbarRow.width
    /** The header with the chip of the parks in full needs this much
        (measured while it shows it): when it doesn't fit (a small screen, a
        longer language), the chip shows the lock, the count and an icon */
    property real headerFullWidth: 0
    readonly property bool parkChipCompact: compact || headerFullWidth > headerRow.width

    readonly property var fixtures: Core.patch.fixtures
    /** The words typed in «Search» of the list ([]: none), and the fixtures
     *  that have them: those the list shows */
    readonly property var searchWords: Search.words(patchSearch.text)
    readonly property var found: searchWords.length === 0 ? fixtures
                                 : fixtures.filter(f => Search.matches(f, searchWords, Theme.kindName(f.kind)))

    function isSelected(id) { return selectedIds.indexOf(id) >= 0 }

    /** The fixtures with parked channels: { id: how many } */
    readonly property var parked: Core.safety.parkedFixtures
    /** Some fixture of the selection is parked */
    readonly property bool selectionParked: selectedIds.some(id => parked[id] !== undefined)
    /** Every fixture of the selection is protected from the grand master */
    readonly property bool selectionGmProtected: {
        const sel = fixtures.filter(f => selectedIds.indexOf(f.id) >= 0)
        return sel.length > 0 && sel.every(f => f.gmProtected)
    }
    /** Every parked fixture of the selection stays parked in blackout too */
    readonly property bool selectionParkedInBlackout: {
        Core.safety.parkedFixtures
        return Core.safety.parkInBlackout(selectedIds)
    }
    /** What the fixture menu shows of the selection: its fixtures in the order of the list,
     *  and how many are protected from the grand master, protected special effects, parked,
     *  and parked in blackout too */
    function menuSummary() {
        const parkedNow = page.parked   // (parksChanged, setParkInBlackout too)
        const sel = selectedFixtures().sort((a, b) => (a.universe - b.universe) || (a.address - b.address))
        const parkedIds = sel.filter(f => parkedNow[f.id] !== undefined).map(f => f.id)
        return { fixtures: sel, total: sel.length, gm: sel.filter(f => f.gmProtected).length,
                 effects: sel.filter(f => f.protected).length, parked: parkedIds.length,
                 blackout: parkedIds.filter(id => Core.safety.parkInBlackout([id])).length }
    }

    /** The groups isolated on the plan (their ids, in the order they were
     *  isolated; none: empty): a click on a group in the plan view shows it
     *  alone, the other fixtures locked (faded, nothing selects them);
     *  Ctrl+click on another one shows it too. Not saved: it ends on leaving
     *  the plan view and with the show (its groups go); a group deleted
     *  leaves it */
    property var isolatedGroupIds: []
    /** Those groups as Core.patch.groups has them now (their fixtures follow them) */
    readonly property var isolatedGroups: {
        const groups = Core.patch.groups
        return isolatedGroupIds.map(id => groups.find(g => g.id === id)).filter(g => g !== undefined)
    }
    /** Their names, one after the other (what the messages say) */
    readonly property string isolatedName: isolatedGroups.map(g => g.name).join(" + ")
    /** How many fixtures they hold, without repeats */
    readonly property int isolatedCount: unionOf(isolatedGroups).length
    function unionOf(groups) {
        let ids = []
        for (const g of groups)
            for (const id of g.fixtures)
                if (ids.indexOf(id) < 0)
                    ids.push(id)
        return ids
    }
    function isIsolated(groupId) { return isolatedGroupIds.indexOf(groupId) >= 0 }
    onPlanViewChanged: if (!planView) endIsolation()
    // a group isolated deleted, or the show with it (a group of the next
    // show may have its id): it leaves the isolation (the last one ends it)
    Connections {
        target: Core.patch
        function onGroupsChanged() {
            const kept = page.isolatedGroupIds.filter(id => Core.patch.groups.some(g => g.id === id))
            if (kept.length !== page.isolatedGroupIds.length)
                page.isolatedGroupIds = kept
        }
    }

    /** The fixtures locked while $groups are isolated: those of $all that
     *  aren't in any of them, as an object used as a set (id → true); none
     *  without a group */
    function lockedOutside(groups, all) {
        let locked = {}
        if (!groups || groups.length === 0)
            return locked
        let inGroups = {}
        for (const g of groups)
            for (const id of g.fixtures)
                inGroups[id] = true
        for (const f of all) {
            if (inGroups[f.id] !== true)
                locked[f.id] = true
        }
        return locked
    }
    readonly property var lockedIds: lockedOutside(isolatedGroups, fixtures)
    function isLocked(id) { return lockedIds[id] === true }
    // the selection only ever holds fixtures that aren't locked
    onLockedIdsChanged: {
        const kept = selectedIds.filter(id => !isLocked(id))
        if (kept.length !== selectedIds.length)
            selectedIds = kept
    }

    /** $groupId alone on the plan: the selection keeps its fixtures that were selected */
    function isolate(groupId) { isolatedGroupIds = [groupId] }
    function endIsolation() {
        if (isolatedGroupIds.length > 0)
            isolatedGroupIds = []
    }

    /** A click on a group. In the list views, or with Ctrl/Shift and no
     *  group isolated, it selects its fixtures (Ctrl/Shift adds them). In the
     *  plan view a click isolates the group, and on a group isolated ends the
     *  isolation; Ctrl/Shift+click on another group isolates it too and adds
     *  its fixtures to the selection (on one isolated: all of it selected) */
    function clickGroup(group, modifiers) {
        const additive = (modifiers & (Qt.ControlModifier | Qt.ShiftModifier)) !== 0
        if (!planView || (additive && isolatedGroupIds.length === 0)) {
            select(group.fixtures, additive)
        } else if (additive) {
            if (!isIsolated(group.id))
                isolatedGroupIds = isolatedGroupIds.concat([group.id])
            // (added, never toggled: all of it)
            const add = group.fixtures.filter(id => !isLocked(id) && !isSelected(id))
            if (add.length > 0)
                selectedIds = selectedIds.concat(add)
        } else if (isIsolated(group.id)) {
            endIsolation()
        } else {
            isolate(group.id)
        }
    }
    /** A click on a selection of a group: its fixtures, all of them. In the
     *  plan view, when some are locked, a plain click first isolates its group
     *  if they are all in it, else ends the isolation (a selection saved from
     *  fixtures of several groups); Ctrl/Shift adds those that aren't locked */
    function clickSelection(selection, modifiers) {
        const additive = (modifiers & (Qt.ControlModifier | Qt.ShiftModifier)) !== 0
        if (planView && isolatedGroupIds.length > 0 && selection.fixtures.some(id => isLocked(id))) {
            if (additive) {
                if (selection.fixtures.every(id => isLocked(id))) {
                    page.message(qsTr("No fixture of “%1” is in “%2”").arg(selection.name).arg(isolatedName), false)
                    return
                }
            } else {
                const own = Core.patch.groups.find(g => g.id === selection.groupId)
                if (own && selection.fixtures.every(id => own.fixtures.indexOf(id) >= 0))
                    isolate(selection.groupId)
                else
                    endIsolation()
            }
        }
        select(selection.fixtures, additive)
    }
    /** A selection pattern of the menu of a group, on its fixtures (with
     *  another group isolated, that one first) */
    function selectPattern(groupId, groupFixtures, pattern) {
        if (planView && isolatedGroupIds.length > 0 && !isIsolated(groupId))
            isolate(groupId)
        select(Core.patch.patternSelection(groupFixtures, pattern), false)
    }
    /** «All»: every fixture, those of the group isolated, or in the list
     *  those the search finds */
    function selectAll() {
        selectedIds = (view === "list" ? found : fixtures).filter(f => !isLocked(f.id)).map(f => f.id)
    }

    /** $ids selected (additive: added; a single one asked for toggles), never
     *  a locked fixture */
    function select(ids, additive) {
        const all = Array.from(ids)
        // (asked for: several, of which one isn't locked, are added, not toggled)
        const toggle = additive && all.length === 1
        let s = additive ? selectedIds.slice() : []
        for (let id of all.filter(id => !isLocked(id))) {
            let i = s.indexOf(id)
            if (toggle && i >= 0)
                s.splice(i, 1)          // ctrl+click toggles
            else if (i < 0)
                s.push(id)
        }
        selectedIds = s
    }
    /** What a drag on the empty stage of the plan draws: "band" («Recuadro»),
     *  "lasso" («Lazo») or "stroke" («Trazo»). For the session */
    property string pickTool: "band"
    /** Fixtures picked on the plan: $ids with $mode ("replace", "add",
     *  "remove", "toggle": planpick.js apply), never a locked fixture */
    function pick(ids, mode) {
        selectedIds = Pick.apply(selectedIds, Array.from(ids).filter(id => !isLocked(id)), mode)
    }

    /** The fixture clicked last in the list: Shift+click selects from it */
    property int anchorId: -1
    /** A click on a fixture of the list: alone, Ctrl toggles it, Shift selects
     *  every fixture shown from the last one clicked (in that direction: the
     *  order of the selection), Ctrl+Shift adds them */
    function clickFixture(id, modifiers) {
        const order = rows.filter(r => !r.header).map(r => r.fixture.id)
        const from = order.indexOf(anchorId)
        const to = order.indexOf(id)
        if ((modifiers & Qt.ShiftModifier) && from >= 0 && to >= 0) {
            let range = order.slice(Math.min(from, to), Math.max(from, to) + 1)
            if (to < from)
                range.reverse()
            select(range, (modifiers & Qt.ControlModifier) !== 0)
            return
        }
        select([id], (modifiers & Qt.ControlModifier) !== 0)
        anchorId = id
    }

    /** Folded in the list: the types (their header) whose fixtures don't show */
    property var foldedTypes: []
    /** Folded in the fixture groups: the groups whose selections don't show */
    property var foldedGroups: []
    function toggleFolded(list, key) {
        return list.indexOf(key) >= 0 ? list.filter(k => k !== key) : list.concat([key])
    }

    signal message(string text, bool isError)
    /** «Fixtures of this show» is wanted (its chip; Main has the dialog) */
    signal showFixturesWanted()
    /** «Revisar» (Parte 2 · 6): the panel of the check of the setup (Main) */
    signal checkWanted()

    /** Parte 2 · 6 (window.showProblem): $ids in view, selected. $view:
     *  "list" (unfolded, scrolled to the first one), "plan" (the isolation
     *  ended if one of them is outside it, the plan moved to them when they
     *  aren't all in sight; $cover: the pixels of its right side under the
     *  panel of the check) or "groups" ($ids: fixture groups, the fixtures
     *  of the first one selected, the list of the groups on it) */
    function reveal(ids, view, cover) {
        const wanted = Array.from(ids || [])
        if (view === "groups") {
            const groups = Core.patch.groups
            const first = groups.findIndex(g => wanted.indexOf(g.id) >= 0)
            if (first < 0)
                return
            // (w6fix: the list and the grid show the selection as they are,
            // the plan isolates a group on a click: from it, the list. Never
            // "groups" as the view: no view has that name, the body went blank)
            if (planView)
                page.view = "list"
            select(groups[first].fixtures, false)
            groupList.positionViewAtIndex(first, ListView.Contain)
            return
        }
        if (view === "plan") {
            page.view = "plan"
            // (outside the stage, on one spot: it is seen from above)
            stagePlan.front = false
            if (wanted.some(id => isLocked(id)))
                endIsolation()
            select(wanted, false)
            Qt.callLater(() => stagePlan.reveal(wanted, cover || 0))
            return
        }
        page.view = "list"
        patchSearch.text = ""
        // (their types unfolded: else their rows aren't in the list)
        const keys = rows.filter(r => r.header && r.ids.some(id => wanted.indexOf(id) >= 0)).map(r => r.key)
        if (keys.some(k => foldedTypes.indexOf(k) >= 0))
            foldedTypes = foldedTypes.filter(k => keys.indexOf(k) < 0)
        select(wanted, false)
        Qt.callLater(() => {
            const at = rows.findIndex(r => !r.header && wanted.indexOf(r.fixture.id) >= 0)
            if (at >= 0)
                table.positionViewAtIndex(Math.max(0, at - 1), ListView.Beginning)
        })
    }
    /** «Altura y orientación» on $ids, selected (a row of the check) */
    function openAim(ids) {
        select(ids, false)
        aimDialog.openFor(page.selectedIds)
    }
    /** Parts of another show into this one (Core.importFromShow) */
    function importShow(file, patch, scenes, parts) {
        const done = Core.importFromShow(file, patch, scenes, parts)
        if (done.length)
            page.message(done, false)
        else
            page.message(Core.lastError, true)
    }

    /** «Importar otra vez…» (a row of the check): the file of the table */
    function importTableAgain() {
        tableFileDialog.start()
    }

    /** Parte 2 · 1: what the tooltip of a fixture without its definition
     *  (a stand-in) says: of several channels it can only go dark */
    function standInTip(fx) {
        return fx.darkOnly
               ? qsTr("Its definition is missing: until it comes it can only go dark. Its scenes still send their values; the grand master, Blackout and Stop all take it down; nothing lights it up")
               : qsTr("Its definition is missing: until it comes it works as a dimmer")
    }
    /** The fixtures of the selection whose limits and channel options can
     *  be changed: not those without their definition of several channels */
    function limitable(ids) {
        return ids.filter(id => !fixtures.some(f => f.id === id && f.darkOnly))
    }
    /** Every fixture of the selection is without its definition, of several
     *  channels: Limits does nothing on them */
    readonly property bool selectionDarkOnly: selectedIds.length > 0 && limitable(selectedIds).length === 0

    // the shape tools of the plan, on the selection in its order
    function arrange(shape, options) {
        options.spacing = spacingSpin.value * 10
        options.columns = columnsSpin.value
        options.front = stagePlan.front
        Core.patch.arrange(selectedIds, shape, options)
    }
    /** Developer option --patch-view: list, grid, plan, live, limits, limits-all, effect,
     *  matrix, add (Add fixtures), share (its GDTF-Share browser), import (the Import
     *  menu), look (the plan with its Look menu open on the fixtures of the
     *  last type, on its Icon entry: --keys "key:Right" opens it), and the
     *  fixture menu: menu (on the fixtures protected from the grand master),
     *  menu-one (one parked fixture), menu-free (one fixture neither parked
     *  nor protected), menu-mixed (the protected ones and a parked one: half
     *  switches), menu-effect (a protected special effect), menu-identify
     *  (while they blink), menu-plan (from the plan, on the Spots), menu-edge
     *  (at the bottom right corner), menu-unparked (after unparking
     *  everything, only in that run); show-fixtures (the dialog «Fixtures of
     *  this show», as its chip opens it) */
    function devOpen(what) {
        // (Parte 2 · 1) «Fixtures of this show», as its chip opens it
        if (what === "show-fixtures") {
            view = "list"
            Qt.callLater(page.showFixturesWanted)
            return
        }
        if (what === "import") {
            Qt.callLater(() => importMenu.popupBelow(importButton))
            return
        }
        if (what === "look") {
            view = "plan"
            const types = Core.patch.fixtureTypes
            selectedIds = types.length > 0 ? types[types.length - 1].ids.slice() : []
            Qt.callLater(() => {
                lookMenu.popupBelow(lookButton)
                // (its Icon entry: after the three shapes and their separator)
                lookMenu.currentIndex = 4
            })
            return
        }
        if (what === "add" || what === "share") {
            addDialog.open()
            if (what === "share")
                addDialog.openShare()
            return
        }
        // the special effect dialog on the first protected fixture
        if (what === "effect") {
            selectedIds = fixtures.filter(f => f.protected).slice(0, 1).map(f => f.id)
            effectDialog.openFor(selectedIds)
            return
        }
        // the fixture menu, in its states (the comment above)
        if (what.startsWith("menu")) {
            // (only that run: the show is never saved)
            if (what === "menu-unparked")
                Core.safety.unparkAll()
            // the fixtures protected from the grand master (else the first one)
            let base = fixtures.filter(f => f.gmProtected).map(f => f.id)
            if (base.length === 0 && fixtures.length > 0)
                base = [fixtures[0].id]
            const parkedOne = fixtures.find(f => parked[f.id] !== undefined && !f.protected)
            const free = fixtures.find(f => parked[f.id] === undefined && !f.gmProtected && !f.protected)
            const effects = fixtures.filter(f => f.protected)
            const effect = effects.find(f => parked[f.id] !== undefined) || effects[0]
            let ids = base
            if (what === "menu-one")
                ids = parkedOne ? [parkedOne.id] : []
            else if (what === "menu-free")
                ids = free ? [free.id] : []
            else if (what === "menu-mixed")
                ids = parkedOne && base.indexOf(parkedOne.id) < 0 ? base.concat([parkedOne.id]) : base
            else if (what === "menu-effect")
                ids = effect ? [effect.id] : []
            if (what === "menu-plan") {
                view = "plan"
                // (a show without Spots: the base)
                const spots = fixtures.filter(f => f.name.startsWith("Spot")).map(f => f.id)
                if (spots.length > 0)
                    ids = spots
            }
            selectedIds = ids
            if (what === "menu-identify")
                Core.patch.identify(selectedIds)
            if (what === "menu-plan")
                Qt.callLater(devPlanMenu)
            else if (what === "menu-edge")
                Qt.callLater(() => fixtureMenu.popupAt(page, page.width - 4, page.height - 4))
            else
                Qt.callLater(() => fixtureMenu.popupAt(page, page.width / 3, 160))
            return
        }
        if (what === "limits" || what === "limits-all" || what === "matrix") {
            selectedIds = what === "limits-all" ? fixtures.map(f => f.id)
                                                : fixtures.filter(f => f.hasPan).slice(0, 1).map(f => f.id)
            if (what !== "matrix") optionsDialog.openFor(limitable(selectedIds))
            else matrixDialog.open()
            return
        }
        view = what === "live" ? "plan" : what
        stagePlan.live = what === "live"
        if (what === "plan" || what === "live")
            selectedIds = fixtures.filter(f => f.name.startsWith("Spot")).map(f => f.id)
    }
    /** --patch-view menu-plan: the fixture menu from the middle of the plan,
     *  once it is laid out (else a little later) */
    function devPlanMenu() {
        if (stagePlan.visible && stagePlan.width > 0)
            fixtureMenu.popupAt(stagePlan, stagePlan.width / 2, stagePlan.height / 2)
        else
            devPlanMenuTimer.start()
    }
    Timer {
        id: devPlanMenuTimer
        interval: 300
        onTriggered: page.devPlanMenu()
    }
    /** Developer options --patch-import and --patch-import-pick: the preview of
     *  the import of a table, with the library picker of its first type */
    function devImport(url, pick) {
        tableImportDialog.openFile(url)
        if (pick)
            tableImportDialog.devPick()
    }
    function saveSelection(groupId) {
        let ids = selectedIds.slice()
        prompt.ask(qsTr("New selection"), "", (name) => Core.patch.addSelection(name, groupId, ids))
    }

    /** The fixtures selected, in the order of the selection (the numbers on the plan) */
    function selectedFixtures() {
        return selectedIds.map(id => fixtures.find(f => f.id === id)).filter(f => f !== undefined)
    }

    // inverted axis of the selection: true when every fixture with that axis has it inverted
    function selectionHas(axis) { return selectedFixtures().some(f => f[axis === "pan" ? "hasPan" : "hasTilt"]) }
    function selectionInverted(axis) {
        let sel = selectedFixtures().filter(f => f[axis === "pan" ? "hasPan" : "hasTilt"])
        return sel.length > 0 && sel.every(f => f[axis === "pan" ? "invertPan" : "invertTilt"])
    }
    function invertSelection(axis) {
        let sel = selectedFixtures().filter(f => f[axis === "pan" ? "hasPan" : "hasTilt"])
        Core.patch.setInverted(sel.map(f => f.id), axis, !selectionInverted(axis))
    }

    readonly property bool identifying: Core.patch.identified.length > 0

    // identifying is a patch tool: it stops when leaving the page
    onVisibleChanged: if (!visible) Core.patch.stopIdentify()

    // rows of the list: the fixtures found sorted by address, optionally under
    // a header per fixture type (none folded during a search)
    readonly property var rows: {
        let sorted = found.slice().sort((a, b) => (a.universe - b.universe) || (a.address - b.address))
        if (!groupByType)
            return sorted.map(f => ({ header: false, fixture: f }))

        let groups = {}
        let order = []
        for (let f of sorted) {
            // (Parte 2 · 1: those without their definition, a group of their
            // own, apart from those of that model that have it)
            const title = f.manufacturer.length ? f.manufacturer + " — " + f.model : f.type
            const key = (f.standIn ? "standIn\n" : "") + title
            if (!groups[key]) { groups[key] = []; order.push(key) }
            groups[key].push(f)
        }
        let out = []
        for (let key of order) {
            const folded = searchWords.length === 0 && foldedTypes.indexOf(key) >= 0
            const first = groups[key][0]
            out.push({ header: true, key: key, standIn: !!first.standIn,
                       title: first.manufacturer.length ? first.manufacturer + " — " + first.model : first.type,
                       ids: groups[key].map(f => f.id), folded: folded })
            if (!folded) {
                for (let f of groups[key])
                    out.push({ header: false, fixture: f })
            }
        }
        return out
    }

    // forget deleted fixtures
    onFixturesChanged: selectedIds = selectedIds.filter(id => fixtures.some(f => f.id === id))

    ColumnLayout {
        anchors { fill: parent; margins: 16 }
        spacing: 12

        // header
        RowLayout {
            id: headerRow
            Layout.fillWidth: true
            spacing: 10
            onImplicitWidthChanged: if (!page.parkChipCompact) page.headerFullWidth = implicitWidth

            // the subtitle shortens: the buttons always fit
            Column {
                Layout.fillWidth: true
                Layout.minimumWidth: 90
                Layout.preferredWidth: 160
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: qsTr("Patch")
                    color: Theme.text
                    font.pixelSize: Theme.fontTitle
                    font.weight: Font.Bold
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: qsTr("%n fixture(s) patched", "", Core.patch.fixturesCount)
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }
            HistoryButtons {
                history: Core.patchHistory.history
                onUndo: Core.patchHistory.undo()
                onRedo: Core.patchHistory.redo()
            }

            // parked channels: how many fixtures have them, and unpark them all
            Rectangle {
                visible: Core.safety.parkedCount > 0
                Layout.preferredWidth: parkRow.implicitWidth + 18
                Layout.preferredHeight: 32
                radius: 16
                color: Qt.alpha(Theme.warning, 0.14)
                border.color: Qt.alpha(Theme.warning, 0.6)
                HoverHandler { id: parkChipHover }
                ToolTip.text: qsTr("Parked fixtures: their channels keep a fixed value at the output, above the scenes, the programmer, the grand master and Stop all. Right click a fixture to unpark it")
                ToolTip.visible: parkChipHover.hovered && !unparkAllButton.hovered
                ToolTip.delay: 500
                RowLayout {
                    id: parkRow
                    anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
                    spacing: 6
                    IconLabel { icon: Theme.iconLock; size: 12; color: Theme.readable(Theme.warning) }
                    Text {
                        text: page.parkChipCompact ? Core.safety.parkedCount : qsTr("%n parked", "", Core.safety.parkedCount)
                        color: Theme.text
                        font.pixelSize: Theme.fontSmall
                    }
                    AppButton {
                        id: unparkAllButton
                        text: page.parkChipCompact ? "" : qsTr("Unpark all")
                        iconGlyph: page.parkChipCompact ? Theme.iconUnlock : ""
                        flat: true
                        implicitHeight: 26
                        ToolTip.text: qsTr("Unpark all")
                        ToolTip.visible: page.parkChipCompact && hovered
                        onClicked: page.askUnparkAll()
                    }
                }
            }

            // Parte 2 · 1: the fixture types of the show that aren't simply
            // those of the library: fixtures without their definition
            // (orange), else the types it brought or keeps in its own version
            // (grey; orange when the library has another one). A click opens
            // «Fixtures of this show»; nothing opens by itself
            Rectangle {
                id: showTypesChip
                readonly property int missing: Core.showFixtures.missingCount
                readonly property bool warn: missing > 0 || Core.showFixtures.conflicts.length > 0
                visible: Core.showFixtures.count > 0
                Layout.preferredWidth: showTypesRow.implicitWidth + 24
                Layout.preferredHeight: 32
                radius: 16
                color: warn ? Qt.alpha(Theme.warning, showTypesMouse.containsMouse ? 0.24 : 0.14)
                            : (showTypesMouse.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised)
                border.color: warn ? Qt.alpha(Theme.warning, 0.6) : Theme.border
                MouseArea {
                    id: showTypesMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: page.showFixturesWanted()
                }
                ToolTip.text: missing > 0
                              ? qsTr("%n fixture(s) without their definition: until it comes, those of several channels can only go dark. Click to see them and to find it", "", missing)
                              : qsTr("Fixture types this show brought or keeps in its own version: click to see them")
                ToolTip.visible: showTypesMouse.containsMouse
                ToolTip.delay: 500
                RowLayout {
                    id: showTypesRow
                    anchors.centerIn: parent
                    spacing: 6
                    IconLabel {
                        icon: showTypesChip.missing > 0 ? Theme.iconWarning : Theme.iconLight
                        size: 12
                        color: showTypesChip.warn ? Theme.readable(Theme.warning) : Theme.textDim
                    }
                    Text {
                        // (how many fixtures, as the tooltip, the toast and the dialog say)
                        text: page.parkChipCompact ? String(showTypesChip.missing > 0 ? showTypesChip.missing : Core.showFixtures.count)
                              : showTypesChip.missing > 0 ? qsTr("Missing definitions · %n fixture(s)", "", showTypesChip.missing)
                              : qsTr("Fixtures of the show")
                        color: Theme.text
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }

            // list / grid / plan
            Row {
                spacing: 0
                AppButton {
                    text: qsTr("List")
                    iconGlyph: Theme.iconList
                    highlighted: page.view === "list"
                    onClicked: page.view = "list"
                }
                AppButton {
                    text: qsTr("Channels")
                    iconGlyph: Theme.iconTable
                    highlighted: page.view === "grid"
                    ToolTip.text: qsTr("The 512 channels of each universe: drag a fixture to change its address")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: page.view = "grid"
                }
                AppButton {
                    text: qsTr("2D plan")
                    iconGlyph: Theme.iconGrid
                    highlighted: page.view === "plan"
                    onClicked: { page.view = "plan"; Core.patch.autoLayout(false) }
                }
            }

            // Parte 2 · 6: «Revisar», the check of the setup, with its count
            CheckButton {
                compact: page.parkChipCompact
                onClicked: page.checkWanted()
            }
            AppButton {
                id: importButton
                text: qsTr("Import")
                iconGlyph: Theme.iconImport
                onClicked: importMenu.popupBelow(importButton)
                // the glyphs of the Patch and Scenes pages, of both (layers),
                // and of a table
                ActionMenu {
                    id: importMenu
                    ActionMenuItem {
                        text: qsTr("Patch of another show…")
                        glyph: Theme.iconLight
                        onTriggered: { importDialog.patch = true; importDialog.scenes = false; importDialog.start() }
                    }
                    ActionMenuItem {
                        text: qsTr("Scenes of another show…")
                        glyph: Theme.iconWand
                        onTriggered: { importDialog.patch = false; importDialog.scenes = true; importDialog.start() }
                    }
                    ActionMenuItem {
                        text: qsTr("Patch and scenes of another show…")
                        glyph: Theme.iconLayers
                        onTriggered: { importDialog.patch = true; importDialog.scenes = true; importDialog.start() }
                    }
                    // (also its palettes, playback pages, SHOW pages, mappings)
                    ActionMenuItem {
                        text: qsTr("Choose what to bring from another show…")
                        glyph: Theme.iconImport
                        onTriggered: importChoiceDialog.start()
                    }
                    MenuSection {}
                    // the rig or the fixture table a visualizer exports
                    ActionMenuItem {
                        text: qsTr("Patch from a visualizer (MVR or CSV)…")
                        glyph: Theme.iconTable
                        onTriggered: tableFileDialog.start()
                    }
                }
            }
            // (an icon: with its text the bar doesn't fit at 1440 px)
            AppButton {
                iconGlyph: Theme.iconSaveAs
                enabled: Core.patch.fixturesCount > 0
                ToolTip.text: qsTr("Patch sheet: the fixtures on paper (PDF), for a spreadsheet (CSV) or for a visualizer (MVR)")
                ToolTip.visible: hovered
                ToolTip.delay: 500
                Accessible.name: qsTr("Patch sheet")
                onClicked: sheetDialog.ask(page.selectedIds)
            }
            AppButton {
                text: qsTr("LED matrix")
                iconGlyph: Theme.iconMatrix
                ToolTip.text: qsTr("Patch an LED matrix or strip in one go")
                ToolTip.visible: hovered
                ToolTip.delay: 500
                onClicked: matrixDialog.open()
            }
            AppButton {
                text: qsTr("Add fixtures")
                iconGlyph: Theme.iconPlus
                primary: true
                onClicked: addDialog.open()
            }
        }

        // selection toolbar
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 46
            radius: Theme.radius
            color: Theme.surface
            border.color: Theme.border

            RowLayout {
                id: toolbarRow
                anchors { fill: parent; leftMargin: 10; rightMargin: 10 }
                spacing: 6
                onImplicitWidthChanged: if (!page.toolbarCompact) page.toolbarFullWidth = implicitWidth

                // short labels, as in Program: with "Stop identify" the bar
                // didn't fit at 1440 px in Spanish
                AppButton { text: qsTr("All"); flat: true; onClicked: page.selectAll() }
                AppButton { text: qsTr("None"); flat: true; enabled: page.selectedIds.length > 0; onClicked: page.selectedIds = [] }
                CheckBox {
                    text: qsTr("Group by fixture")
                    checked: page.groupByType
                    visible: page.view === "list"
                    onToggled: page.groupByType = checked
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: qsTr("%n selected", "", page.selectedIds.length)
                    color: page.selectedIds.length ? Theme.text : Theme.textFaint
                    font.pixelSize: Theme.fontSmall
                    rightPadding: 6
                }
                AppButton {
                    text: page.toolbarCompact ? "" : page.identifying ? qsTr("Stop identifying") : qsTr("Identify")
                    iconGlyph: Theme.iconLocate
                    highlighted: page.identifying
                    accentColor: Theme.warning
                    // (not on fixtures without their definition of several
                    // channels only: nothing would blink)
                    enabled: page.identifying || (page.selectedIds.length > 0 && !page.selectionDarkOnly)
                    ToolTip.text: qsTr("Light up the selected fixtures in white, blinking, to find them on stage")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: page.identifySelection()
                }
                AppButton {
                    iconGlyph: Theme.iconArrowsH
                    highlighted: page.selectionInverted("pan")
                    enabled: page.selectionHas("pan")
                    ToolTip.text: qsTr("Invert pan")
                    ToolTip.visible: hovered
                    onClicked: page.invertSelection("pan")
                }
                AppButton {
                    iconGlyph: Theme.iconArrowsV
                    highlighted: page.selectionInverted("tilt")
                    enabled: page.selectionHas("tilt")
                    ToolTip.text: qsTr("Invert tilt")
                    ToolTip.visible: hovered
                    onClicked: page.invertSelection("tilt")
                }
                // (not on fixtures without their definition of several
                // channels: what their channels do isn't known, Parte 2 · 1)
                AppButton {
                    text: page.toolbarCompact ? "" : qsTr("Limits")
                    iconGlyph: Theme.iconRuler
                    enabled: page.selectedIds.length > 0 && !page.selectionDarkOnly
                    ToolTip.text: qsTr("Dimmer, pan and tilt limits, inverted or swapped axes, and the options of each channel")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: optionsDialog.openFor(page.limitable(page.selectedIds))
                }
                // CO2, flames, sparks, confetti: protected, their times, a safety
                // channel (an icon: with its text the bar didn't fit at 1440 px)
                AppButton {
                    iconGlyph: Theme.iconFire
                    enabled: page.selectedIds.length > 0
                    ToolTip.text: qsTr("Protected special effect: it only fires with the effects armed, each fire cut at its maximum time")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: effectDialog.openFor(page.selectedIds)
                }
                Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 24; color: Theme.border }
                AppButton {
                    text: page.toolbarCompact ? "" : qsTr("Edit")
                    iconGlyph: Theme.iconPen
                    ToolTip.text: qsTr("Edit"); ToolTip.visible: page.toolbarCompact && hovered
                    enabled: page.selectedIds.length === 1
                    onClicked: editDialog.edit(page.selectedFixtures()[0])
                }
                AppButton {
                    text: qsTr("Re-address")
                    enabled: page.selectedIds.length > 0
                    onClicked: {
                        // in the order of the selection (the numbers on the plan),
                        // from the lowest address of the selection
                        let sel = page.selectedFixtures()
                        let low = sel.slice().sort((a, b) => a.universe - b.universe || a.address - b.address)[0]
                        readdressDialog.edit(sel.map(f => f.id), low.universe, low.address)
                    }
                }
                AppButton {
                    text: qsTr("Renumber")
                    enabled: page.selectedIds.length > 0
                    ToolTip.text: qsTr("Give the selected fixtures numbers one after the other, in the order you selected them (the command line of Program uses them)")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: {
                        // in the order of the selection (the numbers on the plan),
                        // from its lowest number (the same numbers, in that order)
                        let sel = page.selectedFixtures()
                        let ids = sel.map(f => f.id)
                        let low = Math.min(...sel.map(f => f.number > 0 ? f.number : Infinity))
                        prompt.ask(qsTr("First number"), String(isFinite(low) ? low : 1), (text) => {
                            let error = Core.patch.renumberFixtures(ids, parseInt(text))
                            page.message(error.length > 0 ? error : qsTr("%n fixture(s) renumbered", "", ids.length), error.length > 0)
                        })
                    }
                }
                // (an icon: with its text the bar doesn't fit at 1440 px)
                AppButton {
                    id: copyButton
                    objectName: "patchCopy"
                    iconGlyph: Theme.iconCopy
                    enabled: page.selectedIds.length > 0
                    ToolTip.text: qsTr("Duplicate the selected fixtures, change them for another model, or give them the programming of others")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    Accessible.name: qsTr("Duplicate")
                    onClicked: copyMenu.popupBelow(copyButton)
                    ActionMenu {
                        id: copyMenu
                        ActionMenuItem {
                            text: qsTr("Duplicate…")
                            glyph: Theme.iconCopy
                            onTriggered: duplicateDialog.edit(page.selectedFixtures())
                        }
                        ActionMenuItem {
                            text: qsTr("Copy programming from…")
                            glyph: Theme.iconImport
                            enabled: page.selectedIds.length < page.fixtures.length
                            onTriggered: cloneDialog.edit(page.selectedIds)
                        }
                        ActionMenuItem {
                            text: qsTr("Change fixture…")
                            glyph: Theme.iconRefresh
                            onTriggered: changeDialog.edit(page.selectedFixtures())
                        }
                    }
                }
                AppButton {
                    text: page.toolbarCompact ? "" : qsTr("Create group")
                    iconGlyph: Theme.iconSelect
                    ToolTip.text: qsTr("Create group"); ToolTip.visible: page.toolbarCompact && hovered
                    enabled: page.selectedIds.length > 0
                    onClicked: prompt.ask(qsTr("New fixture group"), "", (name) => Core.patch.createGroup(name, page.selectedIds))
                }
                AppButton {
                    text: page.toolbarCompact ? "" : qsTr("Delete")
                    iconGlyph: Theme.iconTrash
                    accentColor: Theme.danger
                    enabled: page.selectedIds.length > 0
                    ToolTip.text: qsTr("Delete"); ToolTip.visible: page.toolbarCompact && hovered
                    onClicked: deleteConfirm.open()
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // fixture groups, with their selections
            Panel {
                Layout.preferredWidth: 250
                Layout.fillHeight: true
                title: qsTr("Fixture groups")
                // the order of the groups: A to Z (or by hand: drag them by
                // their grip, or Move up / Move down in their menu)
                headerItems: [
                    AppButton {
                        text: "A–Z"
                        flat: true
                        implicitHeight: 26
                        enabled: Core.patch.groups.length > 1
                        ToolTip.text: qsTr("Order the groups alphabetically (also their number in the command line). To order them by hand, drag them by their grip")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        onClicked: Core.patch.sortGroups()
                    }
                ]

                ListView {
                    id: groupList
                    objectName: "patchGroups"
                    anchors { fill: parent; margins: 6 }
                    clip: true
                    spacing: 4
                    ScrollBar.vertical: AppScrollBar {}
                    KeepPlace { keeps: groupList; rows: Core.patch.groups.length }

                    /** A group dragged by its grip: from where, where the mouse
                     *  is in the list, and where it goes */
                    property int dragFrom: -1
                    property int dragTo: -1
                    property point dragAt: Qt.point(0, 0)
                    function dragOver() {
                        const y = contentY + dragAt.y
                        const target = indexAt(width / 2, y)
                        // (between two groups: the one it was over)
                        if (target >= 0)
                            dragTo = target
                        else if (y < originY)
                            dragTo = 0
                        else if (y >= originY + contentHeight)
                            dragTo = count - 1
                    }
                    DragScroll {
                        scrolls: groupList
                        running: groupList.dragFrom >= 0
                        at: groupList.dragAt
                        onScrolled: groupList.dragOver()
                    }

                    delegate: Column {
                        id: groupItem
                        required property int index
                        readonly property var modelData: Core.patch.groups[index] || ({ id: -1, name: "", fixtures: [] })
                        // (out of sight while it is dragged: the press is still its own)
                        ListView.delayRemove: gripMouse.pressed
                        width: groupList.width
                        spacing: 2
                        readonly property var selections: Core.patch.selections.filter(s => s.groupId === modelData.id)
                        readonly property bool folded: page.foldedGroups.indexOf(modelData.id) >= 0

                        Rectangle {
                            id: groupRow
                            width: parent.width
                            height: 44
                            radius: Theme.radiusSmall
                            readonly property bool allSelected: groupItem.modelData.fixtures.length > 0 &&
                                                                groupItem.modelData.fixtures.every(id => page.isSelected(id))
                            readonly property bool dropHere: groupList.dragFrom >= 0 && groupList.dragTo === groupItem.index &&
                                                             groupList.dragTo !== groupList.dragFrom
                            // alone on the plan (the others locked): a thick edge and an eye
                            readonly property bool isolated: page.planView && page.isIsolated(groupItem.modelData.id)
                            color: allSelected ? Qt.alpha(Theme.accent, 0.2)
                                 : isolated ? Qt.alpha(Theme.accent, 0.07)
                                 : (groupMouse.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised)
                            border.color: dropHere || allSelected || isolated ? Theme.accent : Theme.border
                            border.width: dropHere || isolated ? 2 : 1
                            opacity: groupList.dragFrom === groupItem.index ? 0.5 : 1

                            MouseArea {
                                id: groupMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.RightButton
                                // in the plan view a click isolates the group: what it
                                // does, said (its own tip: what it says changes with a
                                // click, also before it shows)
                                ToolTip {
                                    visible: page.planView && groupMouse.containsMouse
                                    delay: 800
                                    text: groupRow.isolated
                                          ? qsTr("Click again or Esc: unlock the other fixtures. Ctrl+click: select all of this group")
                                          : page.isolatedGroupIds.length > 0
                                          ? qsTr("Click: this group alone on the plan instead. Ctrl+click: this group on the plan too, its fixtures added to the selection")
                                          : qsTr("Click: this group alone on the plan, the other fixtures locked. Ctrl+click: add its fixtures to the selection")
                                }
                                onClicked: (ev) => {
                                    if (ev.button === Qt.RightButton) {
                                        groupMenu.groupId = groupItem.modelData.id
                                        groupMenu.groupName = groupItem.modelData.name
                                        groupMenu.fixtures = groupItem.modelData.fixtures
                                        groupMenu.groupIndex = groupItem.index
                                        groupMenu.selectionCount = groupItem.selections.length
                                        groupMenu.popupAt(groupMouse, ev.x, ev.y)
                                    } else {
                                        page.clickGroup(groupItem.modelData, ev.modifiers)
                                    }
                                }
                            }
                            // grip: drag the group to another place in the list
                            IconLabel {
                                id: groupGrip
                                anchors { left: parent.left; leftMargin: 4; verticalCenter: parent.verticalCenter }
                                width: 12
                                icon: Theme.iconGrip
                                size: 12
                                color: gripMouse.containsMouse || gripMouse.pressed ? Theme.text : Theme.textFaint
                                MouseArea {
                                    id: gripMouse
                                    objectName: "patchGroupGrip"
                                    anchors.fill: parent
                                    anchors.margins: -5
                                    hoverEnabled: true
                                    preventStealing: true
                                    cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                                    onPressed: (ev) => {
                                        groupList.dragAt = mapToItem(groupList, ev.x, ev.y)
                                        groupList.dragTo = groupItem.index
                                        groupList.dragFrom = groupItem.index
                                    }
                                    onPositionChanged: (ev) => {
                                        if (!pressed)
                                            return
                                        groupList.dragAt = mapToItem(groupList, ev.x, ev.y)
                                        groupList.dragOver()
                                    }
                                    onReleased: {
                                        const from = groupList.dragFrom
                                        const to = groupList.dragTo
                                        groupList.dragFrom = -1
                                        groupList.dragTo = -1
                                        if (from >= 0 && to >= 0 && to !== from)
                                            Core.patch.moveGroup(from, to)
                                    }
                                    onCanceled: { groupList.dragFrom = -1; groupList.dragTo = -1 }
                                }
                            }
                            // its selections, folded or not
                            AppButton {
                                id: foldButton
                                visible: groupItem.selections.length > 0
                                anchors { left: groupGrip.right; leftMargin: 2; verticalCenter: parent.verticalCenter }
                                implicitWidth: 24
                                implicitHeight: 26
                                flat: true
                                iconGlyph: groupItem.folded ? Theme.iconChevronRight : Theme.iconChevronDown
                                ToolTip.text: groupItem.folded ? qsTr("Show its selections") : qsTr("Hide its selections")
                                ToolTip.visible: hovered
                                ToolTip.delay: 500
                                onClicked: page.foldedGroups = page.toggleFolded(page.foldedGroups, groupItem.modelData.id)
                            }
                            Column {
                                anchors { left: groupGrip.right; leftMargin: foldButton.visible ? 30 : 8; right: parent.right
                                          rightMargin: groupRow.isolated ? 54 : 34; verticalCenter: parent.verticalCenter }
                                Text { width: parent.width; text: groupItem.modelData.name; color: Theme.text; font.weight: Font.DemiBold; elide: Text.ElideRight }
                                Text {
                                    text: qsTr("%n fixture(s)", "", groupItem.modelData.fixtures.length)
                                          + (groupItem.selections.length ? "  ·  " + qsTr("%n selection(s)", "", groupItem.selections.length) : "")
                                    color: groupRow.allSelected ? Theme.textDim : Theme.textFaint
                                    font.pixelSize: Theme.fontSmall
                                }
                            }
                            IconLabel {
                                visible: groupRow.isolated
                                anchors { right: addButton.left; rightMargin: 4; verticalCenter: parent.verticalCenter }
                                icon: Theme.iconEye
                                size: 13
                                color: Theme.accent
                            }
                            AppButton {
                                id: addButton
                                anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
                                implicitWidth: 28
                                implicitHeight: 26
                                flat: true
                                iconGlyph: Theme.iconPlus
                                enabled: page.selectedIds.length > 0
                                ToolTip.text: qsTr("Save the selection, in its order, as a selection of this group")
                                ToolTip.visible: hovered
                                ToolTip.delay: 500
                                onClicked: page.saveSelection(groupItem.modelData.id)
                            }
                        }

                        // its selections: ordered parts of the group
                        Repeater {
                            model: groupItem.folded ? [] : groupItem.selections
                            delegate: Rectangle {
                                id: selectionRow
                                required property var modelData
                                readonly property bool active: JSON.stringify(page.selectedIds) === JSON.stringify(modelData.fixtures)
                                x: 14
                                width: groupItem.width - 14
                                height: 30
                                radius: Theme.radiusSmall
                                color: active ? Qt.alpha(Theme.accent, 0.2) : (selectionMouse.containsMouse ? Theme.surfaceHover : "transparent")
                                border.color: active ? Theme.accent : Theme.border
                                MouseArea {
                                    id: selectionMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    onClicked: (ev) => {
                                        if (ev.button === Qt.RightButton) {
                                            selectionMenu.selectionId = selectionRow.modelData.id
                                            selectionMenu.selectionName = selectionRow.modelData.name
                                            selectionMenu.fixtureCount = selectionRow.modelData.fixtures.length
                                            selectionMenu.popupAt(selectionMouse, ev.x, ev.y)
                                        } else {
                                            page.clickSelection(selectionRow.modelData, ev.modifiers)
                                        }
                                    }
                                }
                                RowLayout {
                                    anchors { fill: parent; leftMargin: 8; rightMargin: 8 }
                                    IconLabel { icon: Theme.iconSelect; size: 11; color: Theme.textDim }
                                    CutText {
                                        Layout.fillWidth: true
                                        text: selectionRow.modelData.name
                                        color: Theme.text
                                        font.pixelSize: Theme.fontSmall
                                    }
                                    Text {
                                        text: selectionRow.modelData.fixtures.length
                                        color: Theme.textFaint
                                        font.pixelSize: Theme.fontSmall
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 30
                        visible: groupList.count === 0
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: qsTr("Select fixtures and press “Create group” to make groups like “Front wash” or “Spots”.")
                        color: Theme.textFaint
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }

            // list
            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: page.view === "list"

                ColumnLayout {
                    anchors { fill: parent; margins: 1 }
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 8
                        Layout.bottomMargin: 0
                        spacing: 10
                        TextField {
                            id: patchSearch
                            objectName: "patchSearch"
                            Layout.fillWidth: true
                            Layout.maximumWidth: 460
                            implicitHeight: 28
                            placeholderText: qsTr("Search: name, fixture, number or address (2.101)…")
                            color: Theme.text
                            font.pixelSize: Theme.fontSmall
                            leftPadding: 26
                            rightPadding: 26
                            background: Rectangle { radius: Theme.radiusSmall; color: Theme.background; border.color: patchSearch.activeFocus ? Theme.accent : Theme.border }
                            // (Esc empties it first, then Stop all)
                            Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && text.length > 0 && !Core.stopFading
                            Keys.onEscapePressed: text = ""
                            IconLabel {
                                anchors { left: parent.left; leftMargin: 8; verticalCenter: parent.verticalCenter }
                                icon: Theme.iconSearch
                                size: 11
                                color: Theme.textFaint
                            }
                            AppButton {
                                anchors { right: parent.right; rightMargin: 2; verticalCenter: parent.verticalCenter }
                                visible: patchSearch.text.length > 0
                                iconGlyph: Theme.iconClose
                                iconSize: 10
                                flat: true
                                implicitHeight: 22
                                leftPadding: 5
                                rightPadding: 5
                                onClicked: patchSearch.text = ""
                            }
                        }
                        Text {
                            visible: page.searchWords.length > 0
                            text: page.found.length + " / " + page.fixtures.length
                            color: page.found.length > 0 ? Theme.textDim : Theme.readable(Theme.warning)
                            font.pixelSize: Theme.fontSmall
                        }
                        Item { Layout.fillWidth: true }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        color: "transparent"
                        RowLayout {
                            anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
                            spacing: 12
                            Item { Layout.preferredWidth: 20 }
                            Text { Layout.preferredWidth: 34; text: "#"; color: Theme.textFaint; font.pixelSize: Theme.fontSmall; font.weight: Font.Bold }
                            Text { Layout.preferredWidth: page.compact ? 140 : 220; text: qsTr("NAME"); color: Theme.textFaint; font.pixelSize: Theme.fontSmall; font.weight: Font.Bold }
                            Text { Layout.preferredWidth: 90; text: qsTr("ADDRESS"); color: Theme.textFaint; font.pixelSize: Theme.fontSmall; font.weight: Font.Bold }
                            Text { Layout.preferredWidth: 60; text: qsTr("CH"); color: Theme.textFaint; font.pixelSize: Theme.fontSmall; font.weight: Font.Bold }
                            Text { Layout.fillWidth: true; visible: !page.compact; elide: Text.ElideRight; text: qsTr("FIXTURE"); color: Theme.textFaint; font.pixelSize: Theme.fontSmall; font.weight: Font.Bold }
                            Text { Layout.preferredWidth: page.compact ? 120 : 160; text: qsTr("MODE"); color: Theme.textFaint; font.pixelSize: Theme.fontSmall; font.weight: Font.Bold }
                            Text { Layout.preferredWidth: 76; text: qsTr("INVERT"); color: Theme.textFaint; font.pixelSize: Theme.fontSmall; font.weight: Font.Bold }
                            Item { Layout.preferredWidth: 32 }
                        }
                        Rectangle { height: 1; color: Theme.border; anchors { left: parent.left; right: parent.right; bottom: parent.bottom } }
                    }

                    ListView {
                        id: table
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        // by count: a change of a fixture (an inversion, a
                        // name) updates its row where it is, the list stays
                        // where it was
                        model: page.rows.length
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: AppScrollBar {}

                        delegate: Loader {
                            id: rowLoader
                            required property int index
                            readonly property var modelData: page.rows[index] || ({ header: true, key: "", title: "", standIn: false, ids: [], folded: false })
                            width: table.width
                            sourceComponent: modelData.header ? headerRow : fixtureRow

                            Component {
                                id: headerRow
                                Rectangle {
                                    height: 36
                                    color: Theme.background
                                    readonly property bool allSelected: rowLoader.modelData.ids.every(id => page.isSelected(id))
                                    // a click on the header folds or unfolds its fixtures
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: page.foldedTypes = page.toggleFolded(page.foldedTypes, rowLoader.modelData.key)
                                    }
                                    RowLayout {
                                        anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
                                        spacing: 10
                                        CheckBox {
                                            checked: parent.parent.allSelected
                                            onClicked: {
                                                if (parent.parent.allSelected)
                                                    page.selectedIds = page.selectedIds.filter(id => rowLoader.modelData.ids.indexOf(id) < 0)
                                                else
                                                    page.select(rowLoader.modelData.ids, true)
                                            }
                                        }
                                        IconLabel {
                                            icon: rowLoader.modelData.folded ? Theme.iconChevronRight : Theme.iconChevronDown
                                            size: 11
                                            color: Theme.textDim
                                        }
                                        // (Parte 2 · 1: without their definition, in orange)
                                        IconLabel {
                                            visible: rowLoader.modelData.standIn
                                            icon: Theme.iconWarning
                                            size: 12
                                            color: Theme.readable(Theme.warning)
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: rowLoader.modelData.standIn
                                                  ? qsTr("%1 · without its definition").arg(rowLoader.modelData.title)
                                                  : rowLoader.modelData.title
                                            color: rowLoader.modelData.standIn ? Theme.readable(Theme.warning) : Theme.text
                                            font.weight: Font.Bold
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            text: qsTr("%n fixture(s)", "", rowLoader.modelData.ids.length)
                                            color: Theme.textFaint
                                            font.pixelSize: Theme.fontSmall
                                        }
                                    }
                                }
                            }

                            Component {
                                id: fixtureRow
                                Rectangle {
                                    readonly property var fx: rowLoader.modelData.fixture
                                    readonly property bool selected: page.isSelected(fx.id)
                                    height: 40
                                    color: selected ? Qt.alpha(Theme.accent, 0.18)
                                                    : (rowMouse.containsMouse ? Theme.surfaceHover : "transparent")

                                    MouseArea {
                                        id: rowMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        // the right button: the menu of the fixture
                                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                                        onClicked: (ev) => {
                                            if (ev.button === Qt.RightButton)
                                                page.openFixtureMenu(fx.id, rowMouse, ev.x, ev.y)
                                            else
                                                page.clickFixture(fx.id, ev.modifiers)
                                        }
                                        onDoubleClicked: (ev) => { if (ev.button === Qt.LeftButton) editDialog.edit(fx) }
                                    }

                                    RowLayout {
                                        anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
                                        spacing: 12
                                        CheckBox {
                                            id: rowCheck
                                            Layout.preferredWidth: 20
                                            checked: parent.parent.selected
                                            // a click on the box adds or takes away its fixture (as
                                            // Ctrl+click); with Shift, the fixtures from the last one clicked
                                            MouseArea {
                                                anchors.fill: parent
                                                onClicked: (ev) => page.clickFixture(rowCheck.parent.parent.fx.id, ev.modifiers | Qt.ControlModifier)
                                            }
                                        }
                                        Text {
                                            Layout.preferredWidth: 34
                                            text: parent.parent.fx.number || ""
                                            color: parent.parent.selected ? Theme.text : Theme.accent
                                            font.family: Theme.monoFamily
                                            font.weight: Font.Bold
                                        }
                                        // its name; a protected special effect, a shield after it
                                        RowLayout {
                                            Layout.preferredWidth: page.compact ? 140 : 220
                                            Layout.maximumWidth: page.compact ? 140 : 220
                                            spacing: 6
                                            CutText {
                                                Layout.fillWidth: true
                                                Layout.maximumWidth: implicitWidth
                                                text: parent.parent.parent.fx.name
                                                color: Theme.text
                                            }
                                            IconLabel {
                                                visible: !!parent.parent.parent.fx.protected
                                                icon: Theme.iconShield
                                                size: 12
                                                color: Core.safety.armed ? Theme.danger : Theme.textDim
                                                HoverHandler { id: shieldHover }
                                                ToolTip.text: qsTr("Protected special effect: it only fires with the effects armed")
                                                ToolTip.visible: shieldHover.hovered
                                            }
                                            // parked: a lock
                                            IconLabel {
                                                readonly property int count: page.parked[parent.parent.parent.fx.id] || 0
                                                visible: count > 0
                                                icon: Theme.iconLock
                                                size: 12
                                                color: Theme.readable(Theme.warning)
                                                HoverHandler { id: lockHover }
                                                ToolTip.text: qsTr("Parked: %n channel(s) with a fixed value at the output", "", count)
                                                ToolTip.visible: lockHover.hovered
                                            }
                                            // protected from the grand master: an anchor
                                            IconLabel {
                                                visible: !!parent.parent.parent.fx.gmProtected
                                                icon: Theme.iconAnchor
                                                size: 12
                                                color: Theme.readable(Theme.accent)
                                                HoverHandler { id: anchorHover }
                                                ToolTip.text: qsTr("Protected from the grand master: it doesn't go down with it")
                                                ToolTip.visible: anchorHover.hovered
                                            }
                                            // Parte 2 · 1: its definition is missing (also in
                                            // the narrow list, without the fixture column)
                                            IconLabel {
                                                visible: !!parent.parent.parent.fx.standIn
                                                icon: Theme.iconWarning
                                                size: 12
                                                color: Theme.readable(Theme.warning)
                                                HoverHandler { id: standInHover }
                                                ToolTip.text: page.standInTip(parent.parent.parent.fx)
                                                ToolTip.visible: standInHover.hovered
                                            }
                                            Item { Layout.fillWidth: true }
                                        }
                                        Text {
                                            Layout.preferredWidth: 90
                                            text: (parent.parent.fx.universe + 1) + " . " + parent.parent.fx.address
                                            color: Theme.text
                                            font.family: Theme.monoFamily
                                        }
                                        Text { Layout.preferredWidth: 60; text: parent.parent.fx.channels; color: Theme.textDim; font.family: Theme.monoFamily }
                                        // (Parte 2 · 1: without its definition, the model
                                        // the show saved it with, in orange)
                                        Text {
                                            Layout.fillWidth: true
                                            visible: !page.compact
                                            text: parent.parent.fx.manufacturer.length ? parent.parent.fx.manufacturer + " — " + parent.parent.fx.model : parent.parent.fx.type
                                            color: parent.parent.fx.standIn ? Theme.readable(Theme.warning) : Theme.textDim
                                            elide: Text.ElideRight
                                            HoverHandler { id: modelHover; enabled: !!parent.parent.parent.fx.standIn }
                                            ToolTip.text: parent.parent.fx.standIn ? page.standInTip(parent.parent.fx) : ""
                                            ToolTip.visible: modelHover.hovered && !!parent.parent.fx.standIn
                                            ToolTip.delay: 500
                                        }
                                        Text { Layout.preferredWidth: page.compact ? 120 : 160; text: parent.parent.fx.mode; color: Theme.textDim; elide: Text.ElideRight }
                                        Row {
                                            Layout.preferredWidth: 76
                                            spacing: 4
                                            AppButton {
                                                implicitHeight: 26; implicitWidth: 36
                                                flat: !highlighted
                                                iconGlyph: Theme.iconArrowsH
                                                visible: parent.parent.parent.fx.hasPan
                                                highlighted: parent.parent.parent.fx.invertPan
                                                ToolTip.text: qsTr("Invert pan"); ToolTip.visible: hovered
                                                onClicked: Core.patch.setInverted([parent.parent.parent.fx.id], "pan", !highlighted)
                                            }
                                            AppButton {
                                                implicitHeight: 26; implicitWidth: 36
                                                flat: !highlighted
                                                iconGlyph: Theme.iconArrowsV
                                                visible: parent.parent.parent.fx.hasTilt
                                                highlighted: parent.parent.parent.fx.invertTilt
                                                ToolTip.text: qsTr("Invert tilt"); ToolTip.visible: hovered
                                                onClicked: Core.patch.setInverted([parent.parent.parent.fx.id], "tilt", !highlighted)
                                            }
                                        }
                                        AppButton {
                                            Layout.preferredWidth: 32
                                            implicitHeight: 26
                                            flat: !highlighted
                                            iconGlyph: Theme.iconLocate
                                            accentColor: Theme.warning
                                            highlighted: Core.patch.identified.indexOf(parent.parent.fx.id) >= 0
                                            // (one without its definition of several channels never blinks)
                                            enabled: highlighted || !parent.parent.fx.darkOnly
                                            ToolTip.text: qsTr("Identify: blink this fixture in white"); ToolTip.visible: hovered
                                            onClicked: page.tellNotIdentified(Core.patch.toggleIdentify(parent.parent.fx.id), 0)
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            objectName: "patchNothing"
                            anchors.centerIn: parent
                            width: Math.min(implicitWidth, parent.width - 40)
                            wrapMode: Text.Wrap
                            horizontalAlignment: Text.AlignHCenter
                            visible: table.count === 0 && page.fixtures.length > 0
                            text: qsTr("No fixture matches “%1”").arg(patchSearch.text)
                            color: Theme.textDim
                        }
                        Column {
                            objectName: "patchFirst"
                            anchors.centerIn: parent
                            visible: page.fixtures.length === 0
                            spacing: 12
                            IconLabel { anchors.horizontalCenter: parent.horizontalCenter; icon: Theme.iconLight; size: 34; color: Theme.textFaint }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: qsTr("Add the fixtures of your rig to start")
                                color: Theme.textDim
                            }
                            AppButton {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: qsTr("Add fixtures")
                                iconGlyph: Theme.iconPlus
                                onClicked: addDialog.open()
                            }
                        }
                    }
                }
            }

            // channels of each universe
            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: page.view === "grid"
                title: qsTr("Channels")

                PatchGrid {
                    anchors { fill: parent; margins: 10 }
                    fixtures: page.fixtures
                    selection: page.selectedIds
                    onSelectRequested: (ids, additive) => page.select(ids, additive)
                    onEditRequested: (fixture) => editDialog.edit(fixture)
                    onMenuRequested: (id, item, x, y) => page.openFixtureMenu(id, item, x, y)
                    onMessage: (text, isError) => page.message(text, isError)
                }
            }

            // 2D plan
            Panel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: page.planView
                title: qsTr("Stage plan")
                // the size of the stage: on the right and at the front (the
                // «−» and «+» on each side of the plan grow or shrink one side)
                headerItems: [
                    Text { text: qsTr("Width (m)"); color: Theme.textDim; font.pixelSize: Theme.fontSmall; anchors.verticalCenter: parent.verticalCenter },
                    SpinBox {
                        from: 1; to: Core.patch.stageRoom.maximum / 1000; editable: true
                        value: Math.round(Core.patch.stageSize.width / 1000)
                        onValueModified: Core.patch.setStageSize(value * 1000, Core.patch.stageSize.height)
                    },
                    Text { text: qsTr("Depth (m)"); color: Theme.textDim; font.pixelSize: Theme.fontSmall; anchors.verticalCenter: parent.verticalCenter },
                    SpinBox {
                        from: 1; to: Core.patch.stageRoom.maximum / 1000; editable: true
                        value: Math.round(Core.patch.stageSize.height / 1000)
                        onValueModified: Core.patch.setStageSize(Core.patch.stageSize.width, value * 1000)
                    },
                    AppButton { text: qsTr("Auto arrange"); iconGlyph: Theme.iconWand; flat: true; onClicked: { stagePlan.front = false; Core.patch.autoLayout(true) } }
                ]

                ColumnLayout {
                    anchors { fill: parent; margins: 8 }
                    spacing: 6

                    // tools: they work on the selection, in its order
                    Flow {
                        Layout.fillWidth: true
                        spacing: 4
                        AppButton {
                            text: qsTr("Live")
                            iconGlyph: Theme.iconEye
                            implicitHeight: 28
                            highlighted: stagePlan.live
                            ToolTip.text: qsTr("Show the colour, dimmer, strobe and gobo of each fixture")
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                            onClicked: stagePlan.live = !stagePlan.live
                        }
                        // what the plan says under each fixture (this plan
                        // remembers its own, «Programar» its own)
                        AppButton {
                            id: labelsButton
                            text: page.compact ? "" : qsTr("Labels")
                            iconGlyph: Theme.iconTag
                            implicitHeight: 28
                            Accessible.name: qsTr("Labels")
                            ToolTip.text: Theme.labelled(page.compact ? qsTr("Labels") : "", qsTr("What the plan says under each fixture"))
                            ToolTip.visible: hovered && !labelsMenu.visible
                            ToolTip.delay: 500
                            onClicked: labelsMenu.popupBelow(labelsButton)
                            PlanLabelsMenu {
                                id: labelsMenu
                                current: Core.settings.planLabelsPatch
                                onChosen: (labels) => Core.settings.planLabelsPatch = labels
                            }
                        }
                        Rectangle { width: 1; height: 28; color: Theme.border }
                        // the tools: select, or move the fixtures
                        Row {
                            spacing: 0
                            AppButton {
                                text: qsTr("Select")
                                iconGlyph: Theme.iconSelect
                                implicitHeight: 28
                                highlighted: stagePlan.tool === "select"
                                ToolTip.text: qsTr("Click or draw around the fixtures to select them")
                                ToolTip.visible: hovered
                                ToolTip.delay: 500
                                onClicked: stagePlan.tool = "select"
                            }
                            AppButton {
                                text: qsTr("Move")
                                iconGlyph: Theme.iconMove
                                implicitHeight: 28
                                highlighted: stagePlan.tool === "move"
                                ToolTip.text: qsTr("Drag the fixtures (the whole selection) or the view")
                                ToolTip.visible: hovered
                                ToolTip.delay: 500
                                onClicked: stagePlan.tool = "move"
                            }
                        }
                        // what a drag on the empty stage draws (to select:
                        // a tool picked leaves «Move»)
                        PlanPickTools {
                            tool: stagePlan.tool === "select" ? page.pickTool : ""
                            compact: page.compact
                            onPicked: (tool) => {
                                page.pickTool = tool
                                stagePlan.tool = "select"
                            }
                        }
                        Rectangle { width: 1; height: 28; color: Theme.border }
                        Text { text: qsTr("Grid"); color: Theme.textDim; font.pixelSize: Theme.fontSmall; height: 28; verticalAlignment: Text.AlignVCenter }
                        ComboBox {
                            id: snapCombo
                            implicitHeight: 28
                            implicitWidth: 110
                            readonly property var steps: [0, 100, 250, 500, 1000]
                            model: [qsTr("Free"), "10 cm", "25 cm", "50 cm", "1 m"]
                            currentIndex: 3
                        }
                        AppButton {
                            id: lookButton
                            text: qsTr("Look")
                            iconGlyph: Theme.iconCircle
                            implicitHeight: 28
                            enabled: page.selectedIds.length > 0
                            ToolTip.text: qsTr("How the selected fixtures look on the plan: their shape and their icon")
                            ToolTip.visible: hovered && !lookMenu.visible
                            ToolTip.delay: 500
                            onClicked: lookMenu.popupBelow(lookButton)
                            // a choice: the shape and the icon the selected
                            // fixtures have now ticked (none when they differ)
                            ActionMenu {
                                id: lookMenu
                                /** The shape of the selected fixtures when they all have
                                 *  the same, else "mixed" (worked out while it is open) */
                                readonly property string current: {
                                    if (!visible)
                                        return "mixed"
                                    const shapes = page.selectedFixtures().map(f => f.shape || "round")
                                    return shapes.length > 0 && shapes.every(s => s === shapes[0]) ? shapes[0] : "mixed"
                                }
                                ActionMenuItem {
                                    text: qsTr("Round")
                                    selected: lookMenu.current === "round"
                                    onTriggered: Core.patch.setFixtureShape(page.selectedIds, "round")
                                }
                                ActionMenuItem {
                                    text: qsTr("Square")
                                    selected: lookMenu.current === "square"
                                    onTriggered: Core.patch.setFixtureShape(page.selectedIds, "square")
                                }
                                ActionMenuItem {
                                    text: qsTr("Rectangle")
                                    selected: lookMenu.current === "rectangle"
                                    onTriggered: Core.patch.setFixtureShape(page.selectedIds, "rectangle")
                                }
                                MenuSection {}
                                // the glyph of each kind of fixture: the one its
                                // fixture and name give, or one chosen by hand
                                ActionMenu {
                                    id: iconMenu
                                    title: qsTr("Icon")
                                    /** The icon chosen for the selected fixtures when they
                                     *  all have the same ("": automatic), else "mixed" */
                                    readonly property string current: {
                                        const icons = page.selectedFixtures().map(f => f.icon)
                                        return icons.length > 0 && icons.every(i => i === icons[0]) ? icons[0] : "mixed"
                                    }
                                    ActionMenuItem {
                                        text: qsTr("Automatic")
                                        selected: iconMenu.current === ""
                                        onTriggered: Core.patch.setFixtureIcon(page.selectedIds, "")
                                    }
                                    MenuSection {}
                                    Instantiator {
                                        model: Core.patch.fixtureKinds
                                        delegate: ActionMenuItem {
                                            required property string modelData
                                            glyph: Theme.kindIcon(modelData)
                                            text: Theme.kindName(modelData)
                                            selected: iconMenu.current === modelData
                                            onTriggered: Core.patch.setFixtureIcon(page.selectedIds, modelData)
                                        }
                                        onObjectAdded: (index, object) => iconMenu.insertItem(index + 2, object)
                                        onObjectRemoved: (index, object) => iconMenu.removeItem(object)
                                    }
                                }
                            }
                        }
                        Rectangle { width: 1; height: 28; color: Theme.border }
                        AppButton {
                            id: arrangeButton
                            text: qsTr("Arrange")
                            iconGlyph: Theme.iconShapes
                            implicitHeight: 28
                            enabled: page.selectedIds.length > 1
                            onClicked: shapeMenu.popupBelow(arrangeButton)
                            // (the arrows of the pan and tilt buttons for the way a
                            // line goes; the grids all have the cells of a table)
                            ActionMenu {
                                id: shapeMenu
                                ActionMenuItem { text: qsTr("Line"); glyph: Theme.iconArrowsH; onTriggered: page.arrange("line", {}) }
                                ActionMenuItem { text: stagePlan.front ? qsTr("Line, up and down") : qsTr("Line, front to back"); glyph: Theme.iconArrowsV; onTriggered: page.arrange("line", { vertical: true }) }
                                ActionMenuItem { text: qsTr("Circle"); glyph: Theme.iconCircle; onTriggered: page.arrange("circle", {}) }
                                ActionMenuItem { text: qsTr("Grid, by rows"); glyph: Theme.iconTable; onTriggered: page.arrange("grid", { order: "rows" }) }
                                ActionMenuItem { text: qsTr("Grid, snake"); glyph: Theme.iconTable; onTriggered: page.arrange("grid", { order: "snake" }) }
                                ActionMenuItem { text: qsTr("Grid, by columns"); glyph: Theme.iconTable; onTriggered: page.arrange("grid", { order: "columns" }) }
                                ActionMenuItem { text: qsTr("Grid, snake by columns"); glyph: Theme.iconTable; onTriggered: page.arrange("grid", { order: "snakeColumns" }) }
                                // along a truss of the plan
                                Instantiator {
                                    model: stagePlan.front ? [] : Core.stage.items.filter(i => i.kind === "truss")
                                    delegate: ActionMenuItem {
                                        required property var modelData
                                        text: qsTr("Along “%1”").arg(modelData.name)
                                        glyph: Theme.iconRuler
                                        onTriggered: Core.stage.spread(modelData.id, page.selectedIds)
                                    }
                                    onObjectAdded: (index, object) => shapeMenu.addItem(object)
                                    onObjectRemoved: (index, object) => shapeMenu.removeItem(object)
                                }
                            }
                        }
                        Text { text: qsTr("Spacing (cm)"); color: Theme.textDim; font.pixelSize: Theme.fontSmall; height: 28; verticalAlignment: Text.AlignVCenter }
                        SpinBox {
                            id: spacingSpin
                            implicitHeight: 28
                            implicitWidth: 110
                            from: 10; to: 2000; stepSize: 10; value: 60; editable: true
                        }
                        Text { text: qsTr("Columns"); color: Theme.textDim; font.pixelSize: Theme.fontSmall; height: 28; verticalAlignment: Text.AlignVCenter }
                        SpinBox {
                            id: columnsSpin
                            implicitHeight: 28
                            implicitWidth: 90
                            from: 1; to: 64; value: 4; editable: true
                        }
                        AppButton {
                            id: alignButton
                            text: qsTr("Align")
                            iconGlyph: Theme.iconAlign
                            implicitHeight: 28
                            enabled: page.selectedIds.length > 1
                            onClicked: alignMenu.popupBelow(alignButton)
                            // a chevron to the side they go to (the back is the top
                            // of the plan); the middles have none
                            ActionMenu {
                                id: alignMenu
                                ActionMenuItem { text: qsTr("Left"); glyph: Theme.iconChevronLeft; onTriggered: Core.patch.align(page.selectedIds, "left") }
                                ActionMenuItem { text: qsTr("Centre"); onTriggered: Core.patch.align(page.selectedIds, "centerX") }
                                ActionMenuItem { text: qsTr("Right"); glyph: Theme.iconChevronRight; onTriggered: Core.patch.align(page.selectedIds, "right") }
                                MenuSection {}
                                ActionMenuItem { text: stagePlan.front ? qsTr("Top") : qsTr("Back"); glyph: Theme.iconChevronUp; onTriggered: Core.patch.align(page.selectedIds, "top", stagePlan.front) }
                                ActionMenuItem { text: qsTr("Middle"); onTriggered: Core.patch.align(page.selectedIds, "centerY", stagePlan.front) }
                                ActionMenuItem { text: stagePlan.front ? qsTr("Bottom") : qsTr("Front"); glyph: Theme.iconChevronDown; onTriggered: Core.patch.align(page.selectedIds, "bottom", stagePlan.front) }
                                MenuSection {}
                                ActionMenuItem { text: qsTr("Distribute across"); glyph: Theme.iconArrowsH; onTriggered: Core.patch.distribute(page.selectedIds, "horizontal") }
                                ActionMenuItem { text: stagePlan.front ? qsTr("Distribute up and down") : qsTr("Distribute front to back"); glyph: Theme.iconArrowsV; onTriggered: Core.patch.distribute(page.selectedIds, "vertical", stagePlan.front) }
                            }
                        }
                        AppButton {
                            iconGlyph: Theme.iconRotate
                            text: "15°"
                            implicitHeight: 28
                            enabled: page.selectedIds.length > 0
                            ToolTip.text: qsTr("Turn the selection 15° (right click: the other way)")
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                            onClicked: Core.patch.rotate(page.selectedIds, 15, stagePlan.front)
                            TapHandler {
                                acceptedButtons: Qt.RightButton
                                onTapped: Core.patch.rotate(page.selectedIds, -15, stagePlan.front)
                            }
                        }
                        AppButton {
                            iconGlyph: Theme.iconRotate
                            text: "90°"
                            implicitHeight: 28
                            enabled: page.selectedIds.length > 0
                            onClicked: Core.patch.rotate(page.selectedIds, 90, stagePlan.front)
                        }
                        Rectangle { width: 1; height: 28; color: Theme.border }
                        // how high they hang and, the moving heads, the way they face (Follow)
                        AppButton {
                            text: qsTr("Height and facing")
                            iconGlyph: Theme.iconLocate
                            implicitHeight: 28
                            enabled: page.selectedIds.length > 0
                            ToolTip.text: qsTr("How high the selected fixtures hang and the way the moving heads face, so Follow can aim them")
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                            onClicked: aimDialog.openFor(page.selectedIds)
                        }
                        // what the plan shows besides the fixtures
                        AppButton {
                            id: stageButton
                            objectName: "stageButton"
                            text: qsTr("Stage")
                            iconGlyph: Theme.iconLayers
                            implicitHeight: 28
                            highlighted: stagePlan.measuring
                            ToolTip.text: qsTr("Truss, screens, risers, texts and a picture under the plan. With «Move» you drag them, and a click opens their settings")
                            ToolTip.visible: hovered && !stageMenu.visible
                            ToolTip.delay: 500
                            onClicked: stageMenu.popupBelow(stageButton)
                            ActionMenu {
                                id: stageMenu
                                readonly property bool picture: !!Core.stage.picture.file
                                function add(kind, name) {
                                    stagePlan.front = false
                                    stagePlan.tool = "move"
                                    Core.stage.locked = false
                                    itemDialog.openFor(Core.stage.add(kind, name), page.selectedIds)
                                }
                                ActionMenuItem { text: qsTr("Add a truss"); glyph: Theme.iconRuler; onTriggered: stageMenu.add("truss", qsTr("Truss")) }
                                ActionMenuItem { text: qsTr("Add an LED screen"); glyph: Theme.iconMatrix; onTriggered: stageMenu.add("screen", qsTr("Screen")) }
                                ActionMenuItem { text: qsTr("Add a riser"); glyph: Theme.iconLayers; onTriggered: stageMenu.add("riser", qsTr("Riser")) }
                                ActionMenuItem { text: qsTr("Add a text"); glyph: Theme.iconTag; onTriggered: stageMenu.add("text", qsTr("Text")) }
                                MenuSection {}
                                ActionMenuItem { text: qsTr("Background picture…"); glyph: Theme.iconOpen; onTriggered: { stagePlan.front = false; pictureDialog.start() } }
                                ActionMenuItem {
                                    text: qsTr("Scale of the picture…")
                                    glyph: Theme.iconRuler
                                    enabled: stageMenu.picture
                                    onTriggered: {
                                        stagePlan.front = false
                                        stagePlan.measuring = !stagePlan.measuring
                                        if (stagePlan.measuring)
                                            page.message(qsTr("Draw a line on the picture over a distance you know"), false)
                                    }
                                }
                                ActionMenuItem {
                                    text: qsTr("Remove the picture")
                                    glyph: Theme.iconTrash
                                    enabled: stageMenu.picture
                                    onTriggered: { stagePlan.measuring = false; Core.stage.setPicture("") }
                                }
                                MenuSection {}
                                ActionMenuItem {
                                    text: qsTr("Locked")
                                    glyph: Theme.iconLock
                                    toggle: true
                                    toggleOn: Core.stage.locked
                                    onTriggered: Core.stage.locked = !Core.stage.locked
                                }
                            }
                        }
                    }

                    StagePlan {
                        id: stagePlan
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        fixtures: page.fixtures
                        selection: page.selectedIds
                        editable: true
                        // groups isolated: the other fixtures locked (the
                        // chip says which, as on the plan of «Programar»)
                        lockedIds: page.lockedIds
                        lockGroups: page.isolatedGroups.map(g => g.name)
                        lockTotal: page.isolatedCount
                        onUnlockRequested: page.endIsolation()
                        // picked once a click or a gesture is done (the order
                        // of a rubber band: the way it is drawn)
                        pickTool: page.pickTool
                        labels: Core.settings.planLabelsPatch
                        onPickRequested: (ids, mode) => page.pick(ids, mode)
                        snap: snapCombo.steps[snapCombo.currentIndex]
                        onMovedBy: (ids, dx, dy) => Core.patch.moveFixtures(ids, dx, dy, snap, front)
                        // a right click on a fixture: its menu
                        onContextRequested: (id, x, y) => page.openFixtureMenu(id, stagePlan, x, y)
                        onStageItemRequested: (id) => itemDialog.openFor(id, page.selectedIds)
                        onVisibleChanged: if (!visible) measuring = false
                        Connections {
                            target: Core.stage
                            function onChanged() { if (!Core.stage.picture.file) stagePlan.measuring = false }
                        }
                        onMeasured: (x, y, length) => {
                            measuring = false
                            prompt.ask(qsTr("How long is that line, in metres?"), (length / 1000).toLocaleString(Qt.locale(), 'f', 2), (text) => {
                                const metres = Theme.parseNumber(text, 0)
                                if (metres > 0)
                                    Core.stage.scalePicture(x, y, metres * 1000 / length)
                            })
                        }
                    }
                }
            }
        }
    }

    /** The menu of a fixture group (a right click on it): the group at the top
     *  (the glyph and colour of its fixtures when they are all of one kind and
     *  type, as the fixture menu), what changes it, and the selection patterns */
    ActionMenu {
        id: groupMenu
        property int groupId: -1
        property string groupName: ""
        property var fixtures: []
        /** Its place in the list */
        property int groupIndex: -1
        /** How many selections it has (its row says it too) */
        property int selectionCount: 0

        /** Its fixtures, worked out only while it is open; all of the same kind
         *  (its glyph), and of the same type (its colour; -1: not) */
        readonly property var members: visible ? page.fixtures.filter(f => groupMenu.fixtures.indexOf(f.id) >= 0) : []
        readonly property bool oneKind: members.length > 0 && members.every(f => f.kind === members[0].kind)
        readonly property int oneType: members.length > 0 && members.every(f => f.colorIndex === members[0].colorIndex)
                                       ? members[0].colorIndex : -1

        MenuHeader {
            glyph: groupMenu.oneKind ? Theme.kindIcon(groupMenu.members[0].kind) : Theme.iconSelect
            glyphColor: Theme.fixtureTypeColor(groupMenu.oneType)
            ringColor: groupMenu.oneType >= 0 ? Theme.fixtureTypeColor(groupMenu.oneType) : Theme.border
            title: groupMenu.groupName
            subtitle: qsTr("%n fixture(s)", "", groupMenu.fixtures.length)
                      + (groupMenu.selectionCount > 0 ? "  ·  " + qsTr("%n selection(s)", "", groupMenu.selectionCount) : "")
        }
        ActionMenuItem {
            text: qsTr("Rename")
            glyph: Theme.iconPen
            onTriggered: prompt.ask(qsTr("Rename group"), groupMenu.groupName, (name) => Core.patch.renameGroup(groupMenu.groupId, name))
        }
        ActionMenuItem {
            text: qsTr("Move up")
            glyph: Theme.iconChevronUp
            enabled: groupMenu.groupIndex > 0
            onTriggered: Core.patch.moveGroup(groupMenu.groupIndex, groupMenu.groupIndex - 1)
        }
        ActionMenuItem {
            text: qsTr("Move down")
            glyph: Theme.iconChevronDown
            enabled: groupMenu.groupIndex >= 0 && groupMenu.groupIndex < Core.patch.groups.length - 1
            onTriggered: Core.patch.moveGroup(groupMenu.groupIndex, groupMenu.groupIndex + 1)
        }
        ActionMenuItem {
            objectName: "groupAddSelection"
            text: qsTr("Add the selection")
            glyph: Theme.iconSelect
            enabled: page.selectedIds.some(id => groupMenu.fixtures.indexOf(id) < 0)
            onTriggered: Core.patch.setGroupFixtures(groupMenu.groupId,
                                                     groupMenu.fixtures.concat(page.selectedIds.filter(id => groupMenu.fixtures.indexOf(id) < 0)))
        }
        ActionMenuItem {
            text: qsTr("Replace with selection")
            glyph: Theme.iconRefresh
            enabled: page.selectedIds.length > 0
            onTriggered: Core.patch.setGroupFixtures(groupMenu.groupId, page.selectedIds)
        }
        // (the «+» of its row)
        ActionMenuItem {
            text: qsTr("Save the selection here…")
            glyph: Theme.iconPlus
            enabled: page.selectedIds.length > 0
            onTriggered: page.saveSelection(groupMenu.groupId)
        }

        // selection patterns, in the order of the group
        MenuSection { title: qsTr("Selection patterns") }
        ActionMenuItem { text: qsTr("Select odd"); onTriggered: page.selectPattern(groupMenu.groupId, groupMenu.fixtures, "odd") }
        ActionMenuItem { text: qsTr("Select even"); onTriggered: page.selectPattern(groupMenu.groupId, groupMenu.fixtures, "even") }
        ActionMenuItem { text: qsTr("Select in reverse order"); onTriggered: page.selectPattern(groupMenu.groupId, groupMenu.fixtures, "reverse") }
        ActionMenuItem { text: qsTr("Select the first half"); onTriggered: page.selectPattern(groupMenu.groupId, groupMenu.fixtures, "firstHalf") }
        ActionMenuItem { text: qsTr("Select the second half"); onTriggered: page.selectPattern(groupMenu.groupId, groupMenu.fixtures, "secondHalf") }
        ActionMenuItem { text: qsTr("Select from the ends to the middle"); onTriggered: page.selectPattern(groupMenu.groupId, groupMenu.fixtures, "outsideIn") }
        ActionMenuItem { text: qsTr("Select from the middle to the ends"); onTriggered: page.selectPattern(groupMenu.groupId, groupMenu.fixtures, "insideOut") }

        MenuSection {}
        ActionMenuItem {
            text: qsTr("Delete group")
            glyph: Theme.iconTrash
            danger: true
            onTriggered: Core.patch.deleteGroup(groupMenu.groupId)
        }
    }

    /** Identify the selection, or stop. A protected special effect (CO2,
     *  flames...) is never identified, nor a fixture without its definition
     *  of several channels (Parte 2 · 1): said */
    function identifySelection() {
        const dark = page.identifying ? 0 : page.selectedIds.length - limitable(page.selectedIds).length
        tellNotIdentified(Core.patch.identify(page.identifying ? [] : page.selectedIds), dark)
    }
    /** $count protected special effects and $dark fixtures without their
     *  definition were left out */
    function tellNotIdentified(count, dark) {
        if (count > 0)
            page.message(qsTr("%n protected special effect(s) not identified: they would fire", "", count), false)
        if (dark > 0)
            page.message(qsTr("%n fixture(s) without their definition not identified: what each channel does isn't known", "", dark), false)
    }

    /** The menu of a fixture (a right click on it, in the list or the plan,
     *  at $x, $y of $item): on the selection, which takes it first when it
     *  isn't in it */
    function openFixtureMenu(id, item, x, y) {
        if (isLocked(id))
            return
        if (!isSelected(id)) {
            select([id], false)
            anchorId = id
        }
        fixtureMenu.popupAt(item, x, y)
    }
    /** The menu of the fixtures: what it acts on at the top, Identify, their
     *  settings, parking them, and unparking the whole show. The same glyphs
     *  as the toolbar, the list and the plan; what is on or off, a switch */
    ActionMenu {
        id: fixtureMenu

        /** The selection (menuSummary), worked out only while it is open */
        readonly property var s: visible ? page.menuSummary()
                                         : ({ fixtures: [], total: 0, gm: 0, effects: 0, parked: 0, blackout: 0 })
        /** A single fixture, or null */
        readonly property var one: s.total === 1 ? s.fixtures[0] : null
        /** All of the same kind (its glyph), and of the same type (its colour; -1: not) */
        readonly property bool oneKind: s.total > 0 && s.fixtures.every(f => f.kind === s.fixtures[0].kind)
        readonly property int oneType: s.total > 0 && s.fixtures.every(f => f.colorIndex === s.fixtures[0].colorIndex)
                                       ? s.fixtures[0].colorIndex : -1

        // what it acts on: the fixture (its number, name, address and type,
        // as the list has them) or how many and which
        MenuHeader {
            glyph: fixtureMenu.oneKind ? Theme.kindIcon(fixtureMenu.s.fixtures[0].kind) : Theme.iconSelect
            glyphColor: Theme.fixtureTypeColor(fixtureMenu.oneType)
            ringColor: fixtureMenu.oneType >= 0 ? Theme.fixtureTypeColor(fixtureMenu.oneType) : Theme.border
            number: fixtureMenu.one && fixtureMenu.one.number > 0 ? String(fixtureMenu.one.number) : ""
            title: fixtureMenu.one ? fixtureMenu.one.name : qsTr("%n fixture(s)", "", fixtureMenu.s.total)
            detail: fixtureMenu.one ? (fixtureMenu.one.universe + 1) + " . " + fixtureMenu.one.address : ""
            subtitle: {
                const one = fixtureMenu.one
                if (one)
                    return one.manufacturer.length ? one.manufacturer + " — " + one.model : one.type
                const s = fixtureMenu.s
                return s.fixtures.slice(0, 3).map(f => f.name).join(", ") + (s.total > 3 ? " +" + (s.total - 3) : "")
            }
        }
        ActionMenuItem {
            text: page.identifying ? qsTr("Stop identifying") : qsTr("Identify")
            glyph: Theme.iconLocate
            glyphColor: page.identifying ? Theme.readable(Theme.warning) : Theme.textDim
            // (not on fixtures without their definition of several channels
            // only: disabled, it says why, as Limits)
            enabled: page.identifying || !page.selectionDarkOnly
            hint: page.identifying ? qsTr("%n blinking", "", Core.patch.identified.length)
                                   : enabled ? "" : qsTr("Without its definition")
            hintColor: Theme.readable(Theme.warning)
            tip: page.identifying ? "" : qsTr("Light up the selected fixtures in white, blinking, to find them on stage")
            onTriggered: page.identifySelection()
        }

        MenuSection { title: qsTr("Settings") }
        // (not on fixtures without their definition of several channels:
        // disabled, it says why)
        ActionMenuItem {
            text: qsTr("Limits…")
            glyph: Theme.iconRuler
            enabled: !page.selectionDarkOnly
            hint: enabled ? "" : qsTr("Without its definition")
            tip: qsTr("Dimmer, pan and tilt limits, inverted or swapped axes, and the options of each channel")
            onTriggered: optionsDialog.openFor(page.limitable(page.selectedIds))
        }
        // CO2, flames: the shield of the list when some are protected
        ActionMenuItem {
            text: qsTr("Special effect…")
            glyph: Theme.iconFire
            mark: fixtureMenu.s.effects > 0 ? Theme.iconShield : ""
            markColor: Core.safety.armed ? Theme.readable(Theme.danger) : Theme.textDim
            hint: fixtureMenu.s.effects > 0 && fixtureMenu.s.effects < fixtureMenu.s.total
                  ? fixtureMenu.s.effects + "/" + fixtureMenu.s.total : ""
            tip: qsTr("Protected special effect: it only fires with the effects armed, each fire cut at its maximum time")
            onTriggered: effectDialog.openFor(page.selectedIds)
        }
        // one at a time (with several, disabled: it says why)
        ActionMenuItem {
            text: qsTr("Edit…")
            glyph: Theme.iconPen
            enabled: page.selectedIds.length === 1
            hint: enabled ? "" : qsTr("One at a time")
            onTriggered: editDialog.edit(page.selectedFixtures()[0])
        }
        ActionMenuItem {
            text: qsTr("Change fixture…")
            glyph: Theme.iconRefresh
            tip: qsTr("Another model or mode for them: they go on doing what they did")
            onTriggered: changeDialog.edit(page.selectedFixtures())
        }
        // the grand master doesn't lower them (house lights, a media server):
        // on when all of them are, halfway when some are; a click sets them all
        ActionMenuItem {
            text: qsTr("Protect from the grand master")
            glyph: Theme.iconAnchor
            glyphColor: page.selectionGmProtected ? Theme.readable(Theme.accent) : Theme.textDim
            toggle: true
            toggleOn: page.selectionGmProtected
            toggleMixed: fixtureMenu.s.gm > 0 && fixtureMenu.s.gm < fixtureMenu.s.total
            hint: toggleMixed ? fixtureMenu.s.gm + "/" + fixtureMenu.s.total : ""
            tip: qsTr("Protected from the grand master: it doesn't go down with it")
            onTriggered: Core.patch.setProtectedFromGrandMaster(page.selectedIds, !page.selectionGmProtected)
        }

        // parked channels: a fixed value at the output, above everything
        // (Stop all and Blackout never unpark them)
        MenuSection {
            title: qsTr("Parking")
            stateGlyph: Theme.iconLock
            stateText: fixtureMenu.s.parked > 0 ? qsTr("%n parked", "", fixtureMenu.s.parked) : ""
            stateColor: Theme.readable(Theme.warning)
        }
        ActionMenuItem {
            text: qsTr("Park as it is now")
            glyph: Theme.iconLock
            tip: qsTr("The channels stay fixed at what goes out now, above the scenes, the programmer, the grand master and Stop all")
            onTriggered: Core.safety.parkCurrent(page.selectedIds)
        }
        ActionMenuItem {
            text: qsTr("Park off")
            glyph: Theme.iconMoon
            tip: qsTr("The intensities (dimmers and colours) at 0 and the other channels as they are now, fixed above everything")
            onTriggered: Core.safety.parkOff(page.selectedIds)
        }
        // (only with some parked: the glyph of the Blackout button)
        ActionMenuItem {
            text: qsTr("Also in blackout")
            glyph: Theme.iconPower
            shown: page.selectionParked
            toggle: true
            toggleOn: page.selectionParkedInBlackout
            toggleMixed: fixtureMenu.s.blackout > 0 && fixtureMenu.s.blackout < fixtureMenu.s.parked
            hint: toggleMixed ? fixtureMenu.s.blackout + "/" + fixtureMenu.s.parked : ""
            tip: qsTr("On: in Blackout the parked intensities keep their value. Off: they go dark with it; pan, tilt and the rest always stay parked")
            onTriggered: Core.safety.setParkInBlackout(page.selectedIds, !page.selectionParkedInBlackout)
        }
        ActionMenuItem {
            text: qsTr("Unpark")
            glyph: Theme.iconUnlock
            glyphColor: Theme.readable(Theme.warning)
            shown: page.selectionParked
            onTriggered: Core.safety.unpark(page.selectedIds)
        }

        // every parked fixture of the show, not only the selected ones
        MenuSection {
            title: qsTr("Whole show")
            shown: Core.safety.parkedCount > 0
        }
        ActionMenuItem {
            objectName: "unparkAll"
            text: qsTr("Unpark all")
            glyph: Theme.iconUnlock
            glyphColor: Theme.readable(Theme.warning)
            shown: Core.safety.parkedCount > 0
            hint: qsTr("%n parked", "", Core.safety.parkedCount)
            chipColor: Theme.warning
            chipGlyph: Theme.iconLock
            hoverColor: Qt.alpha(Theme.warning, 0.16)
            onTriggered: page.askUnparkAll()
        }
    }

    /** The menu of a selection of a group (a right click on it): the selection
     *  at the top, with the glyph and the count of its row */
    ActionMenu {
        id: selectionMenu
        property int selectionId: -1
        property string selectionName: ""
        property int fixtureCount: 0

        MenuHeader {
            glyph: Theme.iconSelect
            title: selectionMenu.selectionName
            subtitle: qsTr("%n fixture(s)", "", selectionMenu.fixtureCount)
        }
        ActionMenuItem {
            text: qsTr("Rename")
            glyph: Theme.iconPen
            onTriggered: prompt.ask(qsTr("Rename selection"), selectionMenu.selectionName, (name) => Core.patch.renameSelection(selectionMenu.selectionId, name))
        }
        MenuSection {}
        ActionMenuItem {
            text: qsTr("Delete selection")
            glyph: Theme.iconTrash
            danger: true
            onTriggered: Core.patch.removeSelection(selectionMenu.selectionId)
        }
    }

    function askUnparkAll() {
        confirm.ask(qsTr("Unpark all the fixtures?"),
                    qsTr("%n parked fixture(s) go back to what the scenes and the programmer say.", "", Core.safety.parkedCount),
                    qsTr("Unpark all"), () => Core.safety.unparkAll())
    }
    ConfirmDialog { id: confirm }

    Popup {
        id: deleteConfirm
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        // (the keyboard too: Esc closes it, also with a group isolated)
        focus: true
        padding: 18
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
        contentItem: ColumnLayout {
            spacing: 12
            Text {
                text: qsTr("Delete %n fixture(s)?", "", page.selectedIds.length)
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
            }
            Text { text: qsTr("Their values are removed from every scene. It can be undone (Ctrl+Z)."); color: Theme.textDim }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                AppButton { text: qsTr("Cancel"); onClicked: deleteConfirm.close() }
                AppButton {
                    text: qsTr("Delete")
                    accentColor: Theme.danger
                    primary: true
                    onClicked: { Core.patch.removeFixtures(page.selectedIds); page.selectedIds = []; deleteConfirm.close() }
                }
            }
        }
    }

    // (the dialogs take the keyboard: with a group isolated, Esc closes them
    // and the isolation stays)
    AddFixtureDialog { id: addDialog; focus: true }
    EditFixtureDialog { id: editDialog; focus: true }
    ReaddressDialog { id: readdressDialog; focus: true }
    DuplicateDialog {
        id: duplicateDialog
        focus: true
        onDuplicated: (ids, text) => { page.selectedIds = ids; page.message(text, false) }
    }
    CloneDialog { id: cloneDialog; focus: true }
    ChangeFixtureDialog { id: changeDialog; focus: true }
    PatchSheetDialog {
        id: sheetDialog
        focus: true
        onMessage: (text, isError) => page.message(text, isError)
    }
    FixtureOptionsDialog { id: optionsDialog; focus: true }
    AimSettingsDialog { id: aimDialog; focus: true }
    SpecialEffectDialog { id: effectDialog; focus: true }
    MatrixDialog {
        id: matrixDialog
        focus: true
        onMessage: (text) => page.message(text, false)
    }
    TextPrompt { id: prompt }
    StageItemDialog { id: itemDialog }
    AppFileDialog {
        id: pictureDialog
        kind: "image"
        title: qsTr("Choose a picture for the plan")
        nameFilters: [qsTr("Images (*.png *.jpg *.jpeg *.svg *.gif *.bmp *.webp)")]
        onAccepted: if (!Core.stage.setPicture(String(selectedFile))) page.message(qsTr("This picture can't be opened"), true)
    }
    PatchImportDialog {
        id: tableImportDialog
        focus: true
        onPlaced: (view) => stagePlan.front = view === "front"
        onMessage: (text, isError) => page.message(text, isError)
    }
    AppFileDialog {
        id: tableFileDialog
        kind: "patchtable"
        title: qsTr("Import the patch of a visualizer")
        nameFilters: [qsTr("Rigs and fixture tables (*.mvr *.csv)"), qsTr("All files (*)")]
        onAccepted: tableImportDialog.openFile(selectedFile)
    }

    AppFileDialog {
        id: importDialog
        property bool patch: true
        property bool scenes: false
        title: patch && scenes ? qsTr("Import the patch and the scenes of a show")
             : patch ? qsTr("Import the patch of a show") : qsTr("Import the scenes of a show")
        nameFilters: [qsTr("Show files (*.qxw)"), qsTr("All files (*)")]
        onAccepted: page.importShow(selectedFile, patch, scenes, [])
    }
    AppFileDialog {
        id: importChoiceDialog
        title: qsTr("Choose the show to import from")
        nameFilters: [qsTr("Show files (*.qxw)"), qsTr("All files (*)")]
        onAccepted: importPartsDialog.ask(
            qsTr("What to bring from that show"),
            qsTr("It is added to this show. What the palettes, the pages and the mappings use is what comes with them; otherwise, what has the same name here."),
            qsTr("Import"), importPartsDialog.all,
            parts => page.importShow(selectedFile, parts.indexOf("patch") >= 0, parts.indexOf("scenes") >= 0,
                                     parts.filter(p => p !== "patch" && p !== "scenes")))
    }
    PartsDialog {
        id: importPartsDialog
        all: ["patch", "scenes", "palettes", "playbacks", "surface", "mappings"]
    }
}
