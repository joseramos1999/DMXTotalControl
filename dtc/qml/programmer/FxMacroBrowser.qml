/*
  DMX Total Control
  FxMacroBrowser.qml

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
import QtQuick.Dialogs
import QtQuick.Layouts
import DMXTotalControl
import DMXTotalControl.Backend
import "fxbrowser.js" as Browser

/**
 * (FX ola B) The FX macros of Programar › FX: a search, the category chips
 * and the tiles. A click puts a macro on the selection, Shift+click adds it
 * on top of the other FX; the tile under the mouse plays it on a row of 8
 * dots. (FX ola C) «On the plan» is a gallery: its tiles, bigger, all play at
 * once on the selected fixtures where they hang. A menu on each tile (a right
 * click, its ⋯) and on the library (the ⋯ of the title: export and import
 * .dtcfxlib files).
 */
ColumnLayout {
    id: browser
    objectName: "fxMacroBrowser"

    /** The parameter chosen in the panel: a macro for any parameter goes on
     *  it; its name */
    property string param: ""
    property string paramLabel: Theme.fxParamLabel(param, "")
    property bool hasSelection: false
    /** The chip shown (Browser.chips) */
    property string chip: "all"
    /** The search, as Core.fxMacros compares it (no case, no accents) */
    readonly property string query: Core.fxMacros.searchKey(search.text)
    readonly property var groups: Browser.groups(chip, Core.fxMacros.macros, Core.fxMacros.showMacros,
                                                 Core.fxMacros.favourites, query)
    readonly property string emptyReason: Browser.emptyReason(chip, groups, query)
    /** Room for the chips (else the categories in a menu) */
    readonly property bool wide: width >= 260
    /** Narrow (1100 px): smaller tiles, the drawing under the ★ and the ⋯,
     *  two of them a row as the old column had */
    readonly property bool compact: width < 250
    /** The patterns over the plan: every tile plays, no mouse needed */
    readonly property bool gallery: chip === "plan"
    readonly property int columns: Browser.columns(width - 10, gallery ? 110 : compact ? 48 : 118, 4)
    /** A short line under the tiles, for 4 s */
    property string status: ""
    /** (FX ola E) Where a macro goes instead of the selection: a function of
     *  the macro, false when it can't (FxMacroDialog). No menus then */
    property var picker: null
    readonly property bool menuOpen: macroMenu.visible || libraryMenu.visible || chipMenu.visible

    /** The tile under the mouse ("": none): it plays while the mouse is on
     *  it, and nothing runs otherwise */
    property string hoveredId: ""
    /** That tile, for its tip (tileTip) */
    property Item tipTile: null
    property double previewStart: 0
    property real previewMs: 0
    /** Core.fxMacros.sample of the tile under the mouse, previewMs after it came */
    property var sampled: ({})
    /** Core.fxMacros.sample of each tile of the gallery, by id */
    property var scenes: ({})
    property double galleryStart: 0
    /** The last dots of a movement: their trail */
    property var trail: []
    readonly property var dotColours: ["#ae3ec9", "#3d8bfd", "#30a46c", "#f5a524", "#e5484d", "#17a2b8", "#d6336c", "#adb5bd"]
    /** A dot lit by an FX of intensity */
    readonly property color lampColour: Theme.isDark ? "#fff4d6" : "#f59f00"

    /** What an export or an import has to say (a toast) */
    signal message(string text, bool isError)
    /** The keys go back to the command line: a macro clicked, the search
     *  emptied with Esc, or hidden with the keys in it (typed on the page,
     *  never in the search) */
    signal keyboardBack()

    function say(text) {
        status = text
        statusTimer.restart()
    }
    function chipName(key) {
        switch (key) {
        case "all": return qsTr("All")
        case "favourites": return qsTr("Favourites")
        case "position": return qsTr("Position")
        case "intensity": return qsTr("Intensity")
        case "colour": return qsTr("Colour")
        case "beam": return qsTr("Beam")
        case "any": return qsTr("Any parameter")
        case "plan": return qsTr("On the plan")
        case "user": return qsTr("Mine")
        case "show": return qsTr("This show")
        default: return key
        }
    }
    function chipGlyph(key) {
        switch (key) {
        case "all": return Theme.iconGrid
        case "favourites": return Theme.iconStar
        case "position": return Theme.iconMove
        case "intensity": return Theme.iconLightbulb
        case "colour": return Theme.iconPalette
        case "beam": return Theme.iconTarget
        case "any": return Theme.iconAsterisk
        case "plan": return Theme.iconLocate
        case "user": return Theme.iconFolder
        case "show": return Theme.iconFile
        default: return ""
        }
    }
    /** What a macro over the plan does, in a sentence ("": another one) */
    function helpOf(id) {
        switch (id) {
        case "plan-spiral": return qsTr("Two arms that turn around the centre")
        case "plan-burst": return qsTr("A hit that starts in the centre and opens out")
        case "plan-implode": return qsTr("A hit that starts at the edges and closes in on the centre")
        case "plan-rings": return qsTr("Three soft rings that open from the centre")
        case "plan-bounce": return qsTr("A hit that crosses from side to side and comes back")
        case "plan-sweep": return qsTr("A hit that crosses from side to side, always the same way")
        case "plan-back-front": return qsTr("A soft wave from the back of the stage to the audience")
        case "plan-diagonal": return qsTr("A soft wave from corner to corner")
        case "plan-beacon": return qsTr("One arm that turns around the centre, with a tail")
        case "plan-propeller": return qsTr("Three soft blades that turn around the centre")
        case "plan-rainbow": return qsTr("The colours of the rainbow in a spiral that turns")
        default: return ""
        }
    }
    /** The parameters of macro $m in words */
    function paramsOf(m) {
        return (m.params || []).map(key => key === "*" ? qsTr("Any parameter") : Theme.fxParamLabel(key, "")).join(", ")
    }
    /** Why macro $m can't go on the selection now, or "" */
    function blockedOf(m) {
        return m.anyParam ? Core.fxMacros.applyBlocked(m.id, param) : ""
    }

    /** A click on a tile: $m on the selection (on top of the other FX: $onTop) */
    function applyMacro(m, onTop) {
        keyboardBack()
        if (!hasSelection) {
            say(qsTr("Select fixtures first"))
            return
        }
        const blocked = blockedOf(m)
        if (blocked.length > 0)
            say(blocked)
        else if (picker !== null) {
            if (!picker(m))
                say(qsTr("None of the selected fixtures has what %1 moves").arg(m.name))
        } else if (!Core.fxMacros.apply(m.id, { param: param, onTop: onTop }))
            say(qsTr("None of the selected fixtures has what %1 moves").arg(m.name))
    }

    /** The tile $id ($tile) under the mouse ($on) or not */
    function hover(id, on, tile) {
        if (on)
            tipTile = tile
        else if (tipTile === tile)
            tipTile = null
        if (on && hoveredId !== id) {
            hoveredId = id
            previewStart = Date.now()
            trail = []
        } else if (!on && hoveredId === id) {
            hoveredId = ""
        }
    }
    function samplePreview() {
        previewMs = Date.now() - previewStart
        sampled = Core.fxMacros.sample(hoveredId, previewMs, param)
        trail = sampled.kind === "position" ? trail.concat([sampled.dots]).slice(-10) : []
    }
    function sampleGallery() {
        let now = {}
        groups.forEach(g => g.items.forEach(m => now[m.id] = Core.fxMacros.sample(m.id, Date.now() - galleryStart, param)))
        scenes = now
    }

    /** The menu of macro $m: by a right click at $x, $y of $item, or under
     *  its ⋯ ($item, no point) */
    function openMenu(m, item, x, y) {
        if (picker !== null)
            return
        macroMenu.macro = m
        macroMenu.swapWhy = Core.fxMacros.swapBlocked(m.id, param)
        macroMenu.copyWhy = blockedOf(m)
        hoveredId = ""
        if (x === undefined)
            macroMenu.popupBelow(item, true)
        else
            macroMenu.popupAt(item, x, y)
    }
    /** The short word beside an entry the macro of the menu can't do now:
     *  $why, the reason of Core.fxMacros */
    function hintOf(why) {
        if (why.length === 0)
            return ""
        if (!hasSelection)
            return qsTr("Select fixtures first")
        if (macroMenu.macro.anyParam && param === "pantilt")
            return qsTr("Not for pan/tilt")
        if (macroMenu.macro.anyParam && Core.fxMacros.applyBlocked(macroMenu.macro.id, param).length > 0)
            return qsTr("Choose a parameter")
        return qsTr("No FX on its parameter")
    }

    /** Export the macros of the user $ids (all of them: none) to $url */
    function exportTo(ids, url) {
        return Core.fxMacros.exportMacros(ids, url)
    }
    /** The export dialog for $ids, its file named $name */
    function askExport(ids, name) {
        exportDialog.ids = ids
        exportDialog.title = ids.length === 1 ? qsTr("Export “%1”").arg(name) : qsTr("Export my FX macros")
        exportDialog.selectedFile = String(Core.dialogFolder("effects")).replace(/\/$/, "") + "/"
                                    + encodeURIComponent(Browser.fileName(name, qsTr("My FX macros"))) + ".dtcfxlib"
        exportDialog.start()
    }
    /** Import $url: a bad file says why and changes nothing; a macro that
     *  differs from one of the user with its id asks what to do */
    function startImport(url) {
        const check = Core.fxMacros.checkImport(url)
        if (!check.ok) {
            browser.message(check.error, true)
            return
        }
        if (check.conflicts.length === 0)
            Core.fxMacros.importMacros(url, ({}))
        else
            conflictDialog.start(url, check.conflicts)
    }

    spacing: 6

    Timer { id: statusTimer; interval: 4000; onTriggered: browser.status = "" }
    // the preview of the tile under the mouse, while it is there (a menu
    // open, the page away: none)
    Timer {
        id: previewTimer
        objectName: "previewTimer"
        interval: 40
        repeat: true
        triggeredOnStart: true
        running: browser.hoveredId.length > 0 && browser.visible && !browser.menuOpen && !browser.gallery
        onTriggered: browser.samplePreview()
        onRunningChanged: if (!running) { browser.sampled = ({}); browser.trail = [] }
    }
    // the gallery, while it is seen (a menu open: it holds still)
    Timer {
        objectName: "galleryTimer"
        interval: 50
        repeat: true
        triggeredOnStart: true
        running: browser.gallery && browser.visible && !browser.menuOpen && browser.Window.visibility !== Window.Minimized
        onRunningChanged: if (running) browser.galleryStart = Date.now()
        onTriggered: browser.sampleGallery()
    }
    // (the tiles made again: the one under the mouse says so again)
    onGroupsChanged: hoveredId = ""
    // (another view of the panel: the keys never stay in a hidden search)
    onVisibleChanged: if (!visible && search.activeFocus) keyboardBack()
    Connections {
        target: Core.fxMacros
        function onMessage(text, isError) { browser.message(text, isError) }
    }

    // ------------------------------------------------------------ title, search, chips
    RowLayout {
        Layout.fillWidth: true
        spacing: 4
        Text {
            Layout.fillWidth: true
            text: qsTr("FX macros")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        AppButton {
            id: libraryMore
            objectName: "libraryMore"
            visible: browser.picker === null
            text: "⋯"
            flat: true
            implicitHeight: 22
            leftPadding: 6
            rightPadding: 6
            ToolTip.text: qsTr("Your macros in a file: export and import")
            ToolTip.visible: hovered && !libraryMenu.visible
            onClicked: { browser.hoveredId = ""; libraryMenu.popupBelow(libraryMore, true) }
        }
    }

    TextField {
        id: search
        objectName: "macroSearch"
        Layout.fillWidth: true
        implicitHeight: 28
        placeholderText: qsTr("Search…")
        color: Theme.text
        font.pixelSize: Theme.fontSmall
        leftPadding: 26
        rightPadding: clearSearch.visible ? 26 : 8
        background: Rectangle { radius: Theme.radiusSmall; color: Theme.background; border.color: search.activeFocus ? Theme.accent : Theme.border }
        // (typed here, not on the command line: Enter does nothing; Esc
        // empties it first, as the command line, and gives the keys back to
        // the command line; then Stop all)
        Keys.onReturnPressed: (event) => event.accepted = true
        Keys.onEnterPressed: (event) => event.accepted = true
        Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && text.length > 0 && !Core.stopFading
        Keys.onEscapePressed: { text = ""; browser.keyboardBack() }
        IconLabel {
            anchors { left: parent.left; leftMargin: 8; verticalCenter: parent.verticalCenter }
            icon: Theme.iconSearch
            size: 11
            color: Theme.textFaint
        }
        AppButton {
            id: clearSearch
            objectName: "searchClear"
            anchors { right: parent.right; rightMargin: 2; verticalCenter: parent.verticalCenter }
            visible: search.text.length > 0
            iconGlyph: Theme.iconClose
            iconSize: 10
            flat: true
            implicitHeight: 22
            leftPadding: 5
            rightPadding: 5
            onClicked: search.text = ""
        }
    }

    // the categories: a chip each when there is room (the favourites with
    // their star)...
    Flow {
        objectName: "macroChips"
        Layout.fillWidth: true
        visible: browser.wide
        spacing: 4
        Repeater {
            model: Browser.chips
            delegate: AppButton {
                id: chipButton
                required property string modelData
                objectName: "macroChip_" + modelData
                text: browser.chipName(modelData)
                iconGlyph: modelData === "favourites" ? Theme.iconStar : ""
                iconSize: 10
                textSize: Theme.fontSmall
                implicitHeight: 24
                leftPadding: 8
                rightPadding: 8
                highlighted: browser.chip === modelData
                onClicked: browser.chip = modelData
            }
        }
    }
    // ... else in a menu, under a button that says the one shown
    AppButton {
        id: chipPicker
        objectName: "macroChipPicker"
        Layout.fillWidth: true
        visible: !browser.wide
        text: browser.chipName(browser.chip)
        implicitHeight: 24
        leftPadding: 8
        rightPadding: 8
        contentItem: RowLayout {
            spacing: 6
            IconLabel { icon: browser.chipGlyph(browser.chip); size: 10; color: Theme.text }
            Text {
                Layout.fillWidth: true
                text: chipPicker.text
                elide: Text.ElideRight
                color: Theme.text
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
            }
            IconLabel { icon: Theme.iconChevronDown; size: 8; color: Theme.textDim }
        }
        onClicked: { browser.hoveredId = ""; chipMenu.popupBelow(chipPicker, false) }
    }

    // ------------------------------------------------------------ the tiles
    Flickable {
        id: tilesFlick
        objectName: "macroTiles"
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        contentHeight: tilesColumn.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: AppScrollBar {}

        Column {
            id: tilesColumn
            width: parent.width - 10
            spacing: 6

            Repeater {
                model: browser.groups
                delegate: Column {
                    id: group
                    required property var modelData
                    width: tilesColumn.width
                    spacing: 4
                    visible: modelData.items.length > 0
                    /** Why its macros, for the parameter chosen, are faded; or "" */
                    readonly property string blocked: {
                        const any = browser.hasSelection && ["any", "plan"].includes(modelData.key)
                                  ? modelData.items.find(m => m.anyParam) : undefined
                        return any === undefined ? "" : browser.blockedOf(any)
                    }

                    Text {
                        objectName: "macroGroup_" + group.modelData.key
                        width: parent.width
                        wrapMode: Text.WordWrap
                        text: browser.chipName(group.modelData.key) + (group.blocked.length > 0 ? " · " + group.blocked : "")
                        color: Theme.textFaint
                        font.pixelSize: 10
                    }
                    Flow {
                        width: parent.width
                        spacing: 4
                        Repeater {
                            model: group.modelData.items
                            delegate: Rectangle {
                                id: tile
                                required property var modelData
                                objectName: "macroTile_" + modelData.id
                                /** Why it can't go on now (a macro for any parameter), or ""
                                 *  (nothing selected: its tip says so, it doesn't fade) */
                                readonly property string blocked: browser.hasSelection ? browser.blockedOf(modelData) : ""
                                readonly property bool previewing: browser.hoveredId === modelData.id && previewTimer.running
                                readonly property bool fromShow: modelData.category === "show"
                                /** What its tip says */
                                readonly property string tip: {
                                    let lines = [modelData.name]
                                    const help = browser.helpOf(modelData.id)
                                    if (help.length > 0)
                                        lines.push(help)
                                    if (fromShow)
                                        lines.push(qsTr("An FX scene of this show"))
                                    if (!browser.hasSelection)
                                        lines.push(qsTr("Select fixtures first"))
                                    if (browser.hasSelection && modelData.anyParam)
                                        lines.push(blocked.length > 0 ? blocked
                                                                      : qsTr("On the parameter chosen on the left: %1").arg(browser.paramLabel))
                                    if (browser.hasSelection && blocked.length === 0 && browser.picker === null)
                                        lines.push(qsTr("Click: on the selection · Shift+click: on top of the other FX"))
                                    if (modelData.perFixture)
                                        lines.push(qsTr("Saved fixture by fixture: %n fixture(s)", "", modelData.fixtureCount))
                                    return lines.join("\n")
                                }
                                width: (tilesColumn.width - (browser.columns - 1) * 4) / browser.columns
                                height: browser.gallery ? Math.round(width * 0.6) + 24 : browser.compact ? 46 : 54
                                radius: Theme.radiusSmall
                                color: tileHover.hovered ? Theme.surfaceHover : Theme.surfaceRaised
                                border.color: Theme.border
                                opacity: blocked.length > 0 ? 0.5 : 1

                                HoverHandler {
                                    id: tileHover
                                    onHoveredChanged: browser.hover(tile.modelData.id, hovered, tile)
                                }
                                MouseArea {
                                    id: tileMouse
                                    anchors.fill: parent
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    // (TouchMenu: it opens its menu itself, below)
                                    readonly property bool holdStays: true
                                    onClicked: (ev) => {
                                        if (ev.button === Qt.RightButton)
                                            browser.openMenu(tile.modelData, tileMouse, ev.x, ev.y)
                                        else
                                            browser.applyMacro(tile.modelData, (ev.modifiers & Qt.ShiftModifier) !== 0)
                                    }
                                    // (a finger held, or the mouse: its menu, as a right
                                    // click, at any width (a small tile hides its ⋯);
                                    // no click after it)
                                    onPressAndHold: (ev) => browser.openMenu(tile.modelData, tileMouse, ev.x, ev.y)
                                }
                                // a favourite: its star; saved fixture by fixture: 1·2·3
                                Row {
                                    id: badges
                                    anchors { left: parent.left; top: parent.top; leftMargin: 4; topMargin: 4 }
                                    spacing: 3
                                    IconLabel {
                                        objectName: "favouriteMark"
                                        visible: !!tile.modelData.favourite
                                        icon: Theme.iconStar
                                        size: 9
                                        color: Theme.warning
                                    }
                                    Text {
                                        visible: !!tile.modelData.perFixture
                                        text: "1·2·3"
                                        color: Theme.textDim
                                        font.pixelSize: 9
                                    }
                                }
                                FxShape {
                                    visible: !tile.previewing && !browser.gallery
                                    anchors { left: parent.left; right: parent.right; top: parent.top }
                                    // (the drawing between the badges and the ⋯; a
                                    // small tile: under them)
                                    anchors.leftMargin: browser.compact ? 3 : (badges.width > 0 && !tile.modelData.panTilt ? badges.width + 8 : 4)
                                    anchors.rightMargin: browser.compact ? 3 : 22
                                    anchors.topMargin: browser.compact ? 13 : 3
                                    height: browser.compact ? 16 : 28
                                    figure: !!tile.modelData.panTilt
                                    value: tile.modelData.panTilt ? tile.modelData.figure : tile.modelData.mode
                                    rotate: tile.modelData.panTilt ? (tile.modelData.rotate || 0) : 0
                                    color: Theme.functionColor(tile.modelData.panTilt ? "EFX" : "FXScene")
                                    lineWidth: 1.2
                                }
                                // under the mouse: the macro on a row of 8
                                Loader {
                                    anchors { left: parent.left; right: parent.right; top: parent.top }
                                    anchors.leftMargin: browser.compact ? 3 : 6
                                    anchors.rightMargin: browser.compact ? 3 : 22
                                    anchors.topMargin: browser.compact ? 13 : 4
                                    height: browser.compact ? 16 : 26
                                    active: tile.previewing
                                    sourceComponent: browser.sampled.width === undefined ? previewComponent : planPreview
                                }
                                // the gallery: the macro on the plan
                                Loader {
                                    anchors { fill: parent; margins: 4; bottomMargin: 20 }
                                    active: browser.gallery
                                    sourceComponent: PlanDots {
                                        objectName: "planDots_" + tile.modelData.id
                                        scene: browser.scenes[tile.modelData.id] || ({})
                                    }
                                }
                                Text {
                                    anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 4 }
                                    horizontalAlignment: Text.AlignHCenter
                                    // (a name from a file of another computer: as it is written)
                                    textFormat: Text.PlainText
                                    text: tile.modelData.name
                                    color: Theme.text
                                    font.pixelSize: Theme.fontSmall
                                    elide: Text.ElideRight
                                }
                                AppButton {
                                    id: tileMore
                                    objectName: "macroMore_" + tile.modelData.id
                                    anchors { right: parent.right; top: parent.top; margins: 2 }
                                    text: "⋯"
                                    flat: true
                                    implicitHeight: 18
                                    leftPadding: 4
                                    rightPadding: 4
                                    textSize: Theme.fontSmall
                                    // (a small tile: only under the mouse, over its drawing)
                                    visible: browser.picker === null && (!browser.compact || tileHover.hovered)
                                    opacity: tileHover.hovered ? 1 : 0.55
                                    onClicked: browser.openMenu(tile.modelData, tileMore)
                                }
                            }
                        }
                    }
                }
            }

            // nothing to show: why, and what to do
            Column {
                width: tilesColumn.width
                spacing: 8
                visible: browser.emptyReason.length > 0
                topPadding: 10
                Text {
                    objectName: "macroEmpty"
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    text: {
                        switch (browser.emptyReason) {
                        case "search": return qsTr("Nothing matches “%1”.").arg(search.text.trim())
                        case "favourites": return qsTr("No favourites yet: mark a macro with ★ in its menu (right click or ⋯).")
                        case "user": return qsTr("No macros of your own yet: put FX on the selection and keep them with “Save as a macro…”.")
                        case "show": return qsTr("This show has no FX scenes.")
                        default: return ""
                        }
                    }
                }
                AppButton {
                    objectName: "searchAll"
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: browser.emptyReason === "search" && browser.chip !== "all"
                    text: qsTr("Search in all")
                    iconGlyph: Theme.iconSearch
                    textSize: Theme.fontSmall
                    implicitHeight: 26
                    onClicked: browser.chip = "all"
                }
            }
        }
    }

    Text {
        objectName: "macroStatus"
        Layout.fillWidth: true
        visible: browser.status.length > 0
        textFormat: Text.PlainText
        text: browser.status
        wrapMode: Text.WordWrap
        color: Theme.warning
        font.pixelSize: Theme.fontSmall
    }
    AppButton {
        id: saveMacro
        objectName: "saveMacro"
        Layout.fillWidth: true
        visible: browser.picker === null
        text: qsTr("Save as a macro…")
        implicitHeight: 28
        enabled: Core.programmer.fxLayers.length > 0
        // (a narrow column: its words cut, its tip says them)
        contentItem: RowLayout {
            spacing: 7
            Item { Layout.fillWidth: true }
            IconLabel {
                icon: Theme.iconSave
                size: 13
                color: saveMacro.enabled ? Theme.text : Theme.textFaint
            }
            Text {
                id: saveText
                // (as wide as its words, less when the column is narrower)
                Layout.fillWidth: true
                Layout.maximumWidth: implicitWidth
                text: saveMacro.text
                elide: Text.ElideRight
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontNormal
                font.weight: Font.DemiBold
                color: saveMacro.enabled ? Theme.text : Theme.textFaint
            }
            Item { Layout.fillWidth: true }
        }
        ToolTip.visible: hovered && saveText.truncated
        ToolTip.text: text
        onClicked: prompt.ask(qsTr("Name of the macro"), "", name => {
            if (Core.fxMacros.save(name).length > 0) {
                // (FX of a parameter at other speeds: it says which one stayed)
                const note = Core.fxMacros.saveNote()
                browser.say(note.length > 0 ? qsTr("Saved in your macros") + "  ·  " + note : qsTr("Saved in your macros"))
            }
        })
    }

    // the tip of the tile under the mouse (one for all of them): its name as
    // it is written (a file of another computer), never read as rich text
    ToolTip {
        id: tileTip
        objectName: "tileTip"
        parent: browser.tipTile || browser
        visible: browser.tipTile !== null && !browser.menuOpen
        delay: 500
        text: browser.tipTile ? browser.tipTile.tip : ""
        contentItem: Text {
            text: tileTip.text
            textFormat: Text.PlainText
            font: tileTip.font
            wrapMode: Text.Wrap
            color: tileTip.palette.toolTipText
        }
    }

    // ------------------------------------------------------------ the preview of a tile
    // 8 dots: lit as the FX of intensity, in the colour of a colour FX, or
    // where a movement takes each one (with its trail), as the engine plays it
    Component {
        id: previewComponent
        Item {
            id: previewItem
            readonly property var dots: browser.sampled.dots || []
            readonly property bool position: browser.sampled.kind === "position"
            readonly property real side: Math.min(width, height)
            readonly property real slot: width / Math.max(1, dots.length)
            readonly property real diameter: Math.max(4, Math.min(12, slot - 4, height - 4))
            /** Where a movement puts the dot $d */
            function pointOf(d) {
                const r = side / 2 - 3
                return Qt.point(width / 2 + (d.x || 0) * r, height / 2 - (d.y || 0) * r)
            }

            Rectangle {
                visible: previewItem.position
                x: (previewItem.width - previewItem.side) / 2
                width: previewItem.side
                height: previewItem.side
                color: "transparent"
                radius: 2
                border.color: Theme.border
            }
            Canvas {
                id: trailCanvas
                anchors.fill: parent
                visible: previewItem.position
                readonly property var trail: browser.trail
                onTrailChanged: requestPaint()
                onPaint: {
                    let ctx = getContext("2d")
                    ctx.reset()
                    const steps = trail.length
                    for (let k = 0; k < steps; k++) {
                        ctx.globalAlpha = 0.5 * (k + 1) / (steps + 1)
                        for (let i = 0; i < trail[k].length; i++) {
                            const p = previewItem.pointOf(trail[k][i])
                            ctx.fillStyle = browser.dotColours[i % browser.dotColours.length]
                            ctx.beginPath()
                            ctx.arc(p.x, p.y, 1.4, 0, Math.PI * 2)
                            ctx.fill()
                        }
                    }
                }
            }
            Repeater {
                model: previewItem.dots.length
                delegate: Item {
                    id: dotItem
                    required property int index
                    readonly property var dot: previewItem.dots[index] || ({})
                    readonly property real size: previewItem.position ? 6 : previewItem.diameter
                    readonly property point at: previewItem.pointOf(dot)
                    width: size
                    height: size
                    x: previewItem.position ? at.x - size / 2 : previewItem.slot * index + (previewItem.slot - size) / 2
                    y: previewItem.position ? at.y - size / 2 : (previewItem.height - size) / 2
                    // (off: its ring)
                    Rectangle {
                        anchors.fill: parent
                        visible: !previewItem.position
                        radius: width / 2
                        color: "transparent"
                        border.color: Theme.borderStrong
                    }
                    Rectangle {
                        objectName: "previewDot_" + dotItem.index
                        anchors.fill: parent
                        radius: width / 2
                        color: previewItem.position ? browser.dotColours[dotItem.index % browser.dotColours.length]
                             : (dotItem.dot.colour || "").length > 0 ? dotItem.dot.colour : browser.lampColour
                        opacity: previewItem.position ? 1 : Math.max(0, Math.min(1, dotItem.dot.level || 0))
                    }
                }
            }
        }
    }

    // ... or, one over the plan, the fixtures where they hang (seen from above,
    // the audience below)
    component PlanDots: Canvas {
        id: planDots
        /** Core.fxMacros.sample */
        property var scene: ({})
        onSceneChanged: requestPaint()
        onPaint: {
            let ctx = getContext("2d")
            ctx.reset()
            const dots = scene.dots || []
            if (dots.length === 0)
                return
            const margin = Math.min(7, height / 8), w = width - 2 * margin, h = height - 2 * margin
            const scale = Math.min(w / Math.max(1, scene.width), h / Math.max(1, scene.depth))
            const left = (width - scene.width * scale) / 2, top = (height - scene.depth * scale) / 2
            // (as big as they fit without touching)
            const room = Math.sqrt(Math.max(1, scene.width * scale) * Math.max(1, scene.depth * scale) / dots.length)
            const alone = Math.max(scene.width, scene.depth) * scale / dots.length
            const r = dots.length < 2 ? Math.min(6, h / 2) : Math.max(1.2, Math.min(6, Math.max(room, alone) * 0.36))
            ctx.lineWidth = 1
            ctx.strokeStyle = Theme.borderStrong
            for (let i = 0; i < dots.length; i++) {
                const d = dots[i]
                ctx.beginPath()
                ctx.arc(left + d.x * scale, top + d.y * scale, r, 0, Math.PI * 2)
                ctx.globalAlpha = 1
                ctx.stroke()
                ctx.globalAlpha = Math.max(0, Math.min(1, d.level))
                ctx.fillStyle = d.colour.length > 0 ? d.colour : browser.lampColour
                ctx.fill()
            }
        }
    }
    Component {
        id: planPreview
        PlanDots { objectName: "planPreview"; scene: browser.sampled }
    }

    // ------------------------------------------------------------ menus
    /** The menu of a macro (a right click, its ⋯): the macro at the top, in
     *  the colour of its curve, with what it moves */
    ActionMenu {
        id: macroMenu
        objectName: "macroMenu"
        property var macro: ({})
        /** Why «Change the shape» can't, «Duplicate in Mine» can't ("": they can) */
        property string swapWhy: ""
        property string copyWhy: ""
        readonly property bool mine: macro.category === "user"
        readonly property bool fromShow: macro.category === "show"

        MenuHeader {
            glyph: macroMenu.fromShow ? Theme.typeIcon("FXScene") : Theme.iconWand
            glyphColor: Theme.functionColor(macroMenu.macro.panTilt ? "EFX" : "FXScene")
            ringColor: glyphColor
            title: macroMenu.macro.name || ""
            detail: macroMenu.macro.perFixture ? "1·2·3" : ""
            subtitle: browser.paramsOf(macroMenu.macro)
        }
        // (not one of the show: it is no macro of its own)
        ActionMenuItem {
            objectName: "menuFavourite"
            shown: !macroMenu.fromShow
            text: qsTr("Favourite")
            glyph: Theme.iconStar
            glyphColor: Theme.warning
            toggle: true
            toggleOn: !!macroMenu.macro.favourite
            onTriggered: Core.fxMacros.setFavourite(macroMenu.macro.id, !macroMenu.macro.favourite)
        }
        ActionMenuItem {
            objectName: "menuSwap"
            text: qsTr("Change the shape")
            glyph: Theme.iconShapes
            enabled: macroMenu.swapWhy.length === 0
            hint: browser.hintOf(macroMenu.swapWhy)
            tip: macroMenu.swapWhy.length > 0 ? macroMenu.swapWhy
                                              : qsTr("The FX of the selection on its parameters take its shape and keep their timing")
            onTriggered: {
                const m = macroMenu.macro
                if (!Core.fxMacros.swapShape(m.id, browser.param))
                    browser.say(qsTr("Those FX have this shape already"))
            }
        }
        ActionMenuItem {
            objectName: "menuDuplicate"
            text: qsTr("Duplicate in Mine")
            glyph: Theme.iconCopy
            enabled: macroMenu.copyWhy.length === 0
            hint: browser.hintOf(macroMenu.copyWhy)
            tip: macroMenu.copyWhy
            onTriggered: {
                const id = Core.fxMacros.duplicate(macroMenu.macro.id, browser.param)
                const copy = Core.fxMacros.macros.find(m => m.id === id)
                if (copy !== undefined)
                    browser.say(qsTr("Copied to your macros: %1").arg(copy.name))
            }
        }
        MenuSection { shown: macroMenu.mine }
        ActionMenuItem {
            objectName: "menuUpdate"
            shown: macroMenu.mine
            text: qsTr("Update with the programmer…")
            glyph: Theme.iconRefresh
            enabled: shown && Core.programmer.fxLayers.length > 0
            hint: shown && !enabled ? qsTr("No FX in the programmer") : ""
            onTriggered: updateConfirm.ask(macroMenu.macro)
        }
        ActionMenuItem {
            objectName: "menuRename"
            shown: macroMenu.mine
            text: qsTr("Rename")
            glyph: Theme.iconPen
            onTriggered: {
                const id = macroMenu.macro.id
                prompt.ask(qsTr("Name of the macro"), macroMenu.macro.name, name => Core.fxMacros.rename(id, name))
            }
        }
        ActionMenuItem {
            objectName: "menuExport"
            shown: macroMenu.mine
            text: qsTr("Export…")
            glyph: Theme.iconDownload
            onTriggered: browser.askExport([macroMenu.macro.id], macroMenu.macro.name)
        }
        MenuSection { shown: macroMenu.mine }
        ActionMenuItem {
            objectName: "menuDelete"
            shown: macroMenu.mine
            text: qsTr("Delete")
            glyph: Theme.iconTrash
            danger: true
            onTriggered: {
                const id = macroMenu.macro.id
                confirm.ask(qsTr("Delete the macro “%1”?").arg(macroMenu.macro.name), qsTr("It goes away from “Mine” in every show."),
                            text, () => Core.fxMacros.remove(id))
            }
        }
    }

    ConfirmDialog { id: confirm }

    /** The categories when the browser is narrow */
    ActionMenu {
        id: chipMenu
        objectName: "chipMenu"
        Instantiator {
            model: Browser.chips
            delegate: ActionMenuItem {
                required property string modelData
                objectName: "chipItem_" + modelData
                text: browser.chipName(modelData)
                glyph: browser.chipGlyph(modelData)
                selected: browser.chip === modelData
                onTriggered: browser.chip = modelData
            }
            onObjectAdded: (index, object) => chipMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => chipMenu.removeItem(object)
        }
    }

    /** The library: all the macros of the user to a file, a file in */
    ActionMenu {
        id: libraryMenu
        objectName: "libraryMenu"
        readonly property int mineCount: Core.fxMacros.macros.filter(m => m.category === "user").length
        ActionMenuItem {
            objectName: "menuExportAll"
            text: qsTr("Export my macros…")
            glyph: Theme.iconDownload
            enabled: libraryMenu.mineCount > 0
            hint: enabled ? String(libraryMenu.mineCount) : qsTr("None yet")
            onTriggered: browser.askExport([], qsTr("My FX macros"))
        }
        ActionMenuItem {
            objectName: "menuImport"
            text: qsTr("Import macros…")
            glyph: Theme.iconImport
            onTriggered: importDialog.start()
        }
    }

    AppFileDialog {
        id: exportDialog
        property var ids: []
        kind: "effects"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "dtcfxlib"
        nameFilters: [qsTr("FX macros (*.dtcfxlib)")]
        onAccepted: browser.exportTo(ids, selectedFile)
    }
    AppFileDialog {
        id: importDialog
        kind: "effects"
        title: qsTr("Import FX macros")
        nameFilters: [qsTr("FX macros (*.dtcfxlib)")]
        onAccepted: browser.startImport(selectedFile)
    }

    // ------------------------------------------------------------ dialogs
    /** «Actualizar con el programador»: asked first */
    Popup {
        id: updateConfirm
        objectName: "updateConfirm"
        property var macro: ({})
        function ask(m) {
            macro = m
            open()
        }
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(460, parent ? parent.width - 32 : 460)
        modal: true
        // (Esc closes it, before Stop all: the window's Esc is an
        // application shortcut, the keys of its content take it first)
        focus: true
        padding: 18
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
        contentItem: ColumnLayout {
            spacing: 12
            focus: true
            Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && !Core.stopFading
            Keys.onEscapePressed: updateConfirm.close()
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                text: qsTr("Update “%1” with the programmer?").arg(updateConfirm.macro.name || "")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("It takes the FX of the programmer now, as “Save as a macro…” keeps them. Its name stays, and so does its place among the favourites.")
                color: Theme.textDim
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                AppButton { text: qsTr("Cancel"); onClicked: updateConfirm.close() }
                AppButton {
                    objectName: "updateYes"
                    text: qsTr("Update")
                    primary: true
                    onClicked: {
                        updateConfirm.close()
                        if (Core.fxMacros.update(updateConfirm.macro.id))
                            browser.say(qsTr("Updated with the programmer: %1").arg(updateConfirm.macro.name))
                    }
                }
            }
        }
    }

    /** An import with macros that differ from the user's with their ids:
     *  one question each, or one for all of them */
    Popup {
        id: conflictDialog
        objectName: "conflictDialog"
        property url file
        property var conflicts: []
        property int at: 0
        property var choices: ({})
        readonly property var current: conflicts[at] || ({})
        function start(url, list) {
            file = url
            conflicts = list
            at = 0
            choices = {}
            sameForAll.checked = false
            open()
        }
        /** $choice ("replace", "both", "skip") for this one (all the rest:
         *  «The same for the others»); after the last one, the import */
        function choose(choice) {
            let chosen = Object.assign({}, choices)
            const last = sameForAll.checked ? conflicts.length : at + 1
            for (let i = at; i < last; i++)
                chosen[conflicts[i].id] = choice
            choices = chosen
            if (last < conflicts.length) {
                at = last
                return
            }
            close()
            Core.fxMacros.importMacros(file, chosen)
        }
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(500, parent ? parent.width - 32 : 500)
        modal: true
        // (a click beside it never imports half: Cancel or Esc; Esc closes
        // it before Stop all, the keys of its content take it first)
        closePolicy: Popup.CloseOnEscape
        focus: true
        padding: 18
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
        contentItem: ColumnLayout {
            spacing: 10
            focus: true
            Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && !Core.stopFading
            Keys.onEscapePressed: conflictDialog.close()
            Text {
                Layout.fillWidth: true
                // (a long file name without spaces breaks inside)
                wrapMode: Text.Wrap
                text: qsTr("Import “%1”").arg(decodeURIComponent(String(conflictDialog.file).split("/").pop()))
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("The file brings another version of one of your macros.")
                color: Theme.textDim
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: versions.implicitHeight + 16
                radius: Theme.radiusSmall
                color: Theme.surfaceRaised
                border.color: Theme.border
                ColumnLayout {
                    id: versions
                    anchors { fill: parent; margins: 8 }
                    spacing: 4
                    Text {
                        objectName: "conflictTheirs"
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: qsTr("In the file: %1").arg(conflictDialog.current.name || "")
                        color: Theme.text
                    }
                    Text {
                        objectName: "conflictYours"
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: qsTr("Yours: %1").arg(conflictDialog.current.existing || "")
                        color: Theme.text
                    }
                }
            }
            Text {
                objectName: "conflictCount"
                visible: conflictDialog.conflicts.length > 1
                text: qsTr("%1 of %2").arg(conflictDialog.at + 1).arg(conflictDialog.conflicts.length)
                color: Theme.textFaint
                font.pixelSize: Theme.fontSmall
            }
            CheckBox {
                id: sameForAll
                objectName: "conflictSameForAll"
                visible: conflictDialog.conflicts.length - conflictDialog.at > 1
                text: qsTr("The same for the others")
                contentItem: Text {
                    leftPadding: sameForAll.indicator.width + sameForAll.spacing
                    text: sameForAll.text
                    color: Theme.text
                    font.pixelSize: Theme.fontNormal
                    verticalAlignment: Text.AlignVCenter
                }
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                layoutDirection: Qt.RightToLeft
                AppButton {
                    objectName: "conflictReplace"
                    text: qsTr("Replace")
                    primary: true
                    ToolTip.text: qsTr("Yours becomes the one of the file")
                    ToolTip.visible: hovered
                    onClicked: conflictDialog.choose("replace")
                }
                AppButton {
                    objectName: "conflictBoth"
                    text: qsTr("Keep both")
                    ToolTip.text: qsTr("The one of the file comes in as a new macro, with (2) after its name")
                    ToolTip.visible: hovered
                    onClicked: conflictDialog.choose("both")
                }
                AppButton {
                    objectName: "conflictSkip"
                    text: qsTr("Skip")
                    ToolTip.text: qsTr("Yours stays as it is")
                    ToolTip.visible: hovered
                    onClicked: conflictDialog.choose("skip")
                }
                AppButton {
                    objectName: "conflictCancel"
                    text: qsTr("Cancel")
                    flat: true
                    ToolTip.text: qsTr("Nothing of the file comes in")
                    ToolTip.visible: hovered
                    onClicked: conflictDialog.close()
                }
            }
        }
    }

    TextPrompt { id: prompt }
}
