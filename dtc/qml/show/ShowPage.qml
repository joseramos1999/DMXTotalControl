/*
  DMX Total Control
  ShowPage.qml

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
 * The SHOW screen: each page is made of
 * sections that tile the screen and split in halves. A section holds a table
 * of buttons or faders that fill its cells, a group, or a utility (clock,
 * timer, BPM, notes, running scenes, DMX levels). Saved with the show.
 * (Barra de pestañas · ola 3) A page can be fixed on the tab bar (the menu of
 * its button, also out of editing: «Fijar en la barra de pestañas»); the
 * anchor on its button says it.
 */
Item {
    id: page

    /** Set by the main window: while locked, navigation and editing are hidden */
    property bool locked: false
    /** Edit lock of the SHOW: its pages are played, not edited */
    property bool editLocked: false
    onEditLockedChanged: if (editLocked) editing = false
    property bool fullScreen: false
    /** In a window of its own: only played there, the main one edits */
    property bool apart: false

    property bool editing: false
    property int currentPage: 0
    property string selectedSection: ""
    property int selectedCell: -1

    signal lockRequested(bool lock)
    signal fullScreenRequested(bool enable)
    /** Edit in Scenes (the menu of a playback) */
    signal openScene(int id)
    /** (Ola 3) The page $id (its ID) fixed on the tab bar ($pin) or taken off
     *  it: Main.qml, behind the password of the setup or the SHOW */
    signal pinWanted(string id, bool pin)
    /** The page on screen, in another window */
    signal windowWanted()
    signal message(string text, bool isError)
    /** The keyboard, for the keys of its buttons */
    function takeKeys() { keyCatcher.forceActiveFocus() }

    readonly property var sectionTypes: [
        { type: "buttons", name: qsTr("Buttons"), icon: Theme.iconGrid },
        { type: "faders", name: qsTr("Faders"), icon: Theme.iconSliders },
        { type: "group", name: qsTr("A group"), icon: Theme.iconLayers },
        { type: "groups", name: qsTr("All the groups"), icon: Theme.iconLayers },
        { type: "playbacks", name: qsTr("Playbacks"), icon: Theme.iconStepForward },
        { type: "mixer", name: qsTr("Live mixer"), icon: Theme.iconSliders },
        { type: "clock", name: qsTr("Clock"), icon: Theme.iconClock },
        { type: "timer", name: qsTr("Timer"), icon: Theme.iconPlay },
        { type: "bpm", name: qsTr("Rhythm: GO and Stop"), icon: Theme.iconBolt },
        { type: "notes", name: qsTr("Notes"), icon: Theme.iconPen },
        { type: "running", name: qsTr("Playing now"), icon: Theme.iconList },
        { type: "dials", name: qsTr("Dials and wheels"), icon: Theme.iconCircle },
        { type: "colour", name: qsTr("Colour wheel"), icon: Theme.iconPalette },
        { type: "xy", name: qsTr("XY grid (pan and tilt)"), icon: Theme.iconTarget },
        { type: "palettes", name: qsTr("Palettes"), icon: Theme.iconPalette },
        { type: "image", name: qsTr("Image"), icon: Theme.iconStar },
        { type: "monitor", name: qsTr("DMX levels"), icon: Theme.iconPlug },
        { type: "empty", name: qsTr("Empty"), icon: Theme.iconClose }
    ]

    function typeName(type) {
        let t = sectionTypes.find(s => s.type === type)
        return t ? t.name : type
    }

    readonly property var pages: Core.surface.pages
    readonly property var rootNode: pages.length > currentPage ? pages[currentPage].root : ({})

    // the selected section, found in the tree of the page
    function findNode(node, id) {
        if (!node || !id)
            return null
        if (node.id === id)
            return node
        return findNode(node.a, id) || findNode(node.b, id)
    }
    readonly property var selectedNode: findNode(rootNode, selectedSection) || ({})

    // (the keyboard first: what is being typed in the panel is of what it
    // leaves)
    function showPage(index) {
        keyCatcher.forceActiveFocus()
        currentPage = index
    }
    function selectSection(id) {
        keyCatcher.forceActiveFocus()
        if (selectedSection !== id)
            selectedCell = -1
        selectedSection = id
    }
    function selectCell(id, cell) {
        keyCatcher.forceActiveFocus()
        selectedSection = id
        selectedCell = cell
    }
    function split(id, orientation) {
        let added = Core.surface.splitSection(currentPage, id, orientation)
        if (added.length)
            selectSection(added)
    }
    function removeSection(id) {
        Core.surface.removeSection(currentPage, id)
        selectedSection = ""
        selectedCell = -1
    }
    /** Undo ($redo: redo) an edit of the pages */
    function travel(redo) {
        if (redo)
            Core.surface.redo()
        else
            Core.surface.undo()
        // (what was selected may be gone)
        if (!findNode(rootNode, selectedSection))
            selectSection("")
    }
    function dropScene(id, cell, functionId) {
        let node = findNode(rootNode, id)
        let props = node && (node.type === "faders" || node.type === "dials") ? { target: "scene", functionId: functionId, targets: [{ target: "scene", functionId: functionId }] }
                                                   : { action: "scene", functionId: functionId }
        Core.surface.setItem(currentPage, id, cell, props)
        selectCell(id, cell)
    }
    function moveCell(id, from, toId, to) {
        if (Core.surface.moveItemTo(currentPage, id, from, toId, to))
            selectCell(toId, to)
        else
            message(qsTr("That control can't go in that section"), true)
    }
    /** The control copied, and the kind of its section: it can be pasted on
     *  any page */
    property var copied: null
    // (of this show: in another one its scenes are others)
    Connections {
        target: Core.surface
        function onCleared() { page.copied = null }
    }
    function copyCell() {
        const item = (selectedNode.items || {})[String(selectedCell)]
        if (item !== undefined)
            copied = { item: item, type: selectedNode.type }
    }
    function pasteCell() {
        if (copied !== null && selectedCell >= 0
                && !Core.surface.pasteItem(currentPage, selectedSection, selectedCell, copied.item, copied.type))
            message(qsTr("That control can't go in that section"), true)
    }
    function stopScene(fid) {
        // (one a fader holds up: only that fader stops it)
        if (Core.surface.holds(fid))
            return
        for (let i = 0; i < Core.zones.count; i++) {
            let zone = Core.zones.zone(i)
            if (zone.isActive(fid)) {
                zone.stop(fid)
                return
            }
        }
        if (Core.effects.isRunning(fid))
            Core.effects.togglePreview(fid)
    }

    // the keys of the buttons of the page
    function keyItem(node, text) {
        if (!node)
            return null
        if (node.split === "none" && node.type === "buttons" && node.items) {
            for (let k in node.items)
                if (node.items[k].key && node.items[k].key === text)
                    return node.items[k]
            return null
        }
        return keyItem(node.a, text) || keyItem(node.b, text)
    }
    // the buttons held from the keyboard, by physical key: the release lets
    // go of the button that was pressed, even when another page shows, the
    // edit mode started or Shift changed the text of the key meanwhile
    property var keyHeld: ({})
    function keyCode(event) { return event.nativeScanCode ? "s" + event.nativeScanCode : "k" + event.key }
    function releaseKey(code) {
        const item = keyHeld[code]
        if (item === undefined)
            return false
        delete keyHeld[code]
        keyButton.trigger(item, false)
        return true
    }
    // (a key held while the page goes away or stops playing: its release
    // may never come here)
    function releaseAllKeys() {
        for (let code of Object.keys(keyHeld))
            releaseKey(code)
    }

    onLockedChanged: if (locked) editing = false
    onEditingChanged: { selectedSection = ""; selectedCell = -1; if (editing) releaseAllKeys(); else pageArea.contentX = 0 }
    // the surface knows it too: Alt+click puts things there
    onCurrentPageChanged: { selectedSection = ""; selectedCell = -1; if (!apart) Core.surface.currentPage = currentPage }
    onPagesChanged: if (currentPage >= pages.length) currentPage = Math.max(0, pages.length - 1)
    onVisibleChanged: if (visible) keyCatcher.forceActiveFocus(); else releaseAllKeys()

    /** Esc while it is edited: nothing is selected any more. True when
     *  something was */
    function takeEsc() {
        if (!editing || selectedSection === "")
            return false
        selectedSection = ""
        selectedCell = -1
        return true
    }

    // buttons played from the keyboard
    Keys.onPressed: (event) => {
        // (auto-repeats of a held key)
        if (keyHeld[keyCode(event)] !== undefined) {
            event.accepted = true
            return
        }
        if (editing || !event.text)
            return
        let item = keyItem(rootNode, event.text.toLowerCase())
        if (item) {
            if (!event.isAutoRepeat) {
                keyHeld[keyCode(event)] = item
                keyButton.trigger(item, true)
            }
            event.accepted = true
        }
    }
    Keys.onReleased: (event) => {
        if (event.isAutoRepeat) {
            if (keyHeld[keyCode(event)] !== undefined)
                event.accepted = true
            return
        }
        if (releaseKey(keyCode(event)))
            event.accepted = true
    }
    // runs a keyboard button the way a click does
    SurfaceButton {
        id: keyButton
        visible: false
        function trigger(item, pressed) {
            keyButton.item = item
            if (pressed) keyButton.down(); else keyButton.up()
        }
    }

    Item {
        id: keyCatcher
        focus: true
        // (the keys go elsewhere now, or the window lost the keyboard)
        onActiveFocusChanged: if (!activeFocus) page.releaseAllKeys()
        Keys.onPressed: (event) => {
            if (!page.editing || page.selectedSection === "")
                return
            if (event.key === Qt.Key_Delete || event.key === Qt.Key_Backspace) {
                if (page.selectedCell >= 0)
                    Core.surface.clearItem(page.currentPage, page.selectedSection, page.selectedCell)
                event.accepted = true
            } else if (event.matches(StandardKey.Copy)) {
                page.copyCell()
                event.accepted = true
            } else if (event.matches(StandardKey.Paste)) {
                page.pasteCell()
                event.accepted = true
            }
        }
    }

    ColumnLayout {
        anchors { fill: parent; margins: 16 }
        spacing: 10

        // header
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            // a long title or hint shortens: the page buttons always fit
            Column {
                Layout.fillWidth: true
                Layout.minimumWidth: 120
                readonly property real textWidth: Math.max(titleMetrics.advanceWidth, hintMetrics.advanceWidth) + 2
                Layout.preferredWidth: textWidth
                Layout.maximumWidth: textWidth
                Text {
                    id: showTitleText
                    width: parent.width
                    elide: Text.ElideRight
                    text: Core.showTitle
                    color: Theme.text
                    font.pixelSize: Theme.fontTitle + 4
                    font.weight: Font.Bold
                    TextMetrics { id: titleMetrics; text: showTitleText.text; font: showTitleText.font }
                }
                Text {
                    id: showHintText
                    width: parent.width
                    elide: Text.ElideRight
                    text: page.locked && !page.apart ? qsTr("Locked — hold the lock button to unlock")
                        : page.editing ? qsTr("Editing — split the sections in half, choose what each one shows, drag scenes onto the buttons")
                        : qsTr("Your show screen")
                    color: page.locked || page.editing ? Theme.warning : Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    TextMetrics { id: hintMetrics; text: showHintText.text; font: showHintText.font }
                    HoverHandler { id: hintHover }
                    ToolTip.text: text
                    ToolTip.visible: truncated && hintHover.hovered
                    ToolTip.delay: 500
                }
            }

            // pages
            Flickable {
                id: pagesView
                objectName: "showPages"
                Layout.leftMargin: 12
                Layout.fillWidth: true
                Layout.minimumWidth: Math.min(220, pagesRow.implicitWidth)
                Layout.preferredWidth: pagesRow.implicitWidth
                Layout.maximumWidth: pagesRow.implicitWidth
                Layout.preferredHeight: 34
                visible: Core.surface.pageCount > 1 || page.editing
                contentWidth: pagesRow.implicitWidth
                contentHeight: height
                clip: true
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds
                interactive: contentWidth > width
                SideWheel { scrolls: pagesView }
                // the page shown, whoever changes it, has its button in sight
                readonly property int current: page.currentPage
                onCurrentChanged: Qt.callLater(showCurrent)
                Component.onCompleted: Qt.callLater(showCurrent)
                function showCurrent() {
                    const tab = pageButtons.itemAt(current)
                    if (tab === null)
                        return
                    pagesRow.forceLayout()
                    contentX = Math.max(0, Math.min(tab.x, Math.max(contentX, tab.x + tab.width - width)))
                }

                Row {
                    id: pagesRow
                    spacing: 4
                    Repeater {
                        id: pageButtons
                        model: page.pages
                        delegate: AppButton {
                            required property var modelData
                            required property int index
                            text: modelData.name
                            // (ola 3) fixed on the tab bar: an anchor
                            iconGlyph: Core.surface.pinned.indexOf(modelData.id) >= 0 ? Theme.iconAnchor : ""
                            highlighted: index === page.currentPage
                            implicitHeight: 34
                            onClicked: page.showPage(index)
                            onDoubleClicked: if (page.editing) pageMenu.rename(index)
                            // (its menu, also out of editing: «Fijar en la barra
                            // de pestañas»; never in the kiosk)
                            MouseArea {
                                id: pageRightClick
                                anchors.fill: parent
                                acceptedButtons: Qt.RightButton
                                enabled: !page.locked && !page.apart
                                onClicked: (mouse) => pageMenu.openFor(parent.index, pageRightClick, mouse.x, mouse.y)
                            }
                        }
                    }
                    AppButton {
                        visible: page.editing
                        iconGlyph: Theme.iconPlus
                        text: qsTr("Page")
                        flat: true
                        implicitHeight: 34
                        onClicked: { commitEdits(); page.showPage(Core.surface.addPage("")) }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            HistoryButtons {
                visible: page.editing
                history: Core.surface.history
                onUndo: page.travel(false)
                onRedo: page.travel(true)
            }
            AppButton {
                objectName: "showEdit"
                text: page.editing ? qsTr("Done") : qsTr("Edit")
                iconGlyph: page.editing ? Theme.iconCheck : Theme.iconPen
                visible: !page.locked && !page.editLocked
                highlighted: page.editing
                accentColor: Theme.warning
                onClicked: { keyCatcher.forceActiveFocus(); page.editing = !page.editing }
            }

            AppButton {
                text: page.fullScreen ? qsTr("Exit full screen") : qsTr("Full screen")
                iconGlyph: page.fullScreen ? Theme.iconCompress : Theme.iconExpand
                visible: !page.locked && !page.apart
                onClicked: page.fullScreenRequested(!page.fullScreen)
                ToolTip.text: "F11"
                ToolTip.visible: hovered
            }

            AppButton {
                iconGlyph: Theme.iconWindow
                visible: !page.locked && !page.apart
                onClicked: page.windowWanted()
                ToolTip.text: qsTr("Open in another window, for another screen")
                ToolTip.visible: hovered
            }

            // locking is a click, unlocking needs a long press
            AppButton {
                id: lockButton
                visible: !page.apart
                text: page.locked ? qsTr("Unlock") : qsTr("Lock")
                iconGlyph: page.locked ? Theme.iconUnlock : Theme.iconLock
                accentColor: Theme.warning
                primary: page.locked
                onClicked: if (!page.locked) page.lockRequested(true)
                onPressAndHold: if (page.locked) page.lockRequested(false)

                Rectangle {
                    visible: page.locked && lockButton.pressed
                    anchors { left: parent.left; bottom: parent.bottom }
                    height: 3
                    color: Theme.text
                    width: 0
                    NumberAnimation on width {
                        running: page.locked && lockButton.pressed
                        from: 0; to: lockButton.width; duration: 800
                    }
                }
            }
        }

        RowLayout {
            id: body
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // the page: sections that tile the screen
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                // in edit mode the properties take room: the page keeps the
                // width its tables need (as wide as without the panel at
                // most) and scrolls sideways
                Flickable {
                    id: pageArea
                    objectName: "showPageArea"
                    readonly property bool scrolls: contentWidth > width + 1
                    anchors.fill: parent
                    contentWidth: page.editing ? Math.max(width, Math.min(rootSection.minimumWidth, body.width)) : width
                    contentHeight: height
                    // (not dragged: the cells, the dividers and the faders take
                    // the drags; the bar and the wheel scroll it)
                    interactive: false
                    clip: scrolls
                    boundsBehavior: Flickable.StopAtBounds
                    function scrollBy(delta) {
                        contentX = Math.max(0, Math.min(contentWidth - width, contentX - delta))
                    }
                    DragScroll { scrolls: pageArea; dragged: dragProxy; running: page.editing && dragProxy.dragging }
                    ScrollBar.horizontal: AppScrollBar { policy: pageArea.scrolls ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff }

                    SectionNode {
                        id: rootSection
                        width: pageArea.contentWidth
                        height: pageArea.contentHeight
                        visible: Core.surface.pageCount > 0
                        nodeData: page.rootNode
                        surface: page
                    }
                }
                // both wheels scroll it, and a touchpad sideways (a table that
                // scrolls takes them first). Each handler gets only the events
                // of its own direction
                WheelHandler {
                    enabled: pageArea.scrolls
                    onWheel: (event) => pageArea.scrollBy(event.angleDelta.y)
                }
                WheelHandler {
                    orientation: Qt.Horizontal
                    enabled: pageArea.scrolls
                    onWheel: (event) => pageArea.scrollBy(event.angleDelta.x)
                }

                // no page yet
                Column {
                    anchors.centerIn: parent
                    visible: Core.surface.pageCount === 0
                    spacing: 12
                    width: Math.min(parent.width - 40, 480)

                    IconLabel { anchors.horizontalCenter: parent.horizontalCenter; icon: Theme.iconGrid; size: 34; color: Theme.textFaint }
                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: qsTr("Build the screen you want for the show: tables of buttons and faders, groups, a clock, a timer… Each section splits in half.")
                        color: Theme.textDim
                    }
                    Row {
                        anchors.horizontalCenter: parent.horizontalCenter
                        spacing: 8
                        visible: !page.locked && !page.editLocked
                        AppButton {
                            text: qsTr("New page")
                            iconGlyph: Theme.iconPen
                            primary: true
                            onClicked: { page.currentPage = Core.surface.addPage(""); page.editing = true }
                        }
                        AppButton {
                            visible: Core.zones.count > 0
                            text: qsTr("Start from my groups")
                            iconGlyph: Theme.iconLayers
                            onClicked: page.currentPage = Core.surface.buildFromGroups()
                        }
                    }
                }
            }

            // edit mode: the selected section and cell
            Panel {
                Layout.preferredWidth: 300
                Layout.fillHeight: true
                visible: page.editing
                title: qsTr("Properties")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0
                    // (playbacks take a scene dropped on them too)
                    readonly property bool table: page.selectedNode.type === "buttons" || page.selectedNode.type === "faders" ||
                                                  page.selectedNode.type === "dials" || page.selectedNode.type === "playbacks"

                    SectionProperties {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredHeight: 1000
                        surface: page
                        section: page.selectedNode
                        cell: page.selectedCell
                    }

                    // the scenes to drag onto the cells, always in sight
                    Rectangle { visible: parent.table; Layout.fillWidth: true; height: 1; color: Theme.border }
                    Text {
                        visible: parent.table
                        Layout.fillWidth: true
                        Layout.margins: 8
                        Layout.bottomMargin: 0
                        wrapMode: Text.WordWrap
                        text: page.selectedNode.type === "playbacks" ? qsTr("Drag a scene onto a playback:") : qsTr("Drag a scene onto a cell:")
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                    }
                    SceneBrowser {
                        visible: parent.table
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        // (a playbacks section has more properties: they keep most of the height)
                        Layout.preferredHeight: page.selectedNode.type === "playbacks" ? 300 : 1000
                        Layout.margins: 8
                        compact: true
                        dragTarget: dragProxy
                        onDragPressed: (area, ev, fn) => page.beginDrag(area, ev, "scene", "", -1, fn.id, fn.name)
                        onDragMoved: dragProxy.dragging = true
                        onDragReleased: dragProxy.drop()
                        onDragCanceled: dragProxy.dragging = false
                    }
                }
            }
        }
    }

    // what is dragged: a scene from the list, or a control to another cell
    Rectangle {
        id: dragProxy
        property string kind
        property string sectionId
        property int cell: -1
        property int functionId: -1
        property string label
        property bool dragging: false

        function drop() {
            if (dragging)
                Drag.drop()
            dragging = false
        }

        z: 100
        width: 150
        height: 40
        radius: Theme.radius
        visible: dragging
        color: Qt.alpha(Theme.accent, 0.35)
        border.color: Theme.accent
        Drag.active: dragging
        Drag.keys: kind === "scene" ? ["dtc-show-scene"] : ["dtc-show-cell"]
        Drag.hotSpot.x: width / 2
        Drag.hotSpot.y: height / 2
        Text {
            anchors { fill: parent; margins: 6 }
            text: dragProxy.label
            color: Theme.text
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }
    function beginDrag(mouseArea, ev, kind, sectionId, cell, functionId, label) {
        let p = mouseArea.mapToItem(page, ev.x, ev.y)
        dragProxy.x = p.x - dragProxy.width / 2
        dragProxy.y = p.y - dragProxy.height / 2
        dragProxy.kind = kind
        dragProxy.sectionId = sectionId
        dragProxy.cell = cell
        dragProxy.functionId = functionId
        dragProxy.label = label
    }
    // for the sections: page.dragItem
    property alias dragItem: dragProxy

    /** The menu of a page (a right click on its button): the page at the
     *  top, renaming it, its place among the pages, (ola 3) fixing it on the
     *  tab bar, deleting it. Out of editing, only fixing it */
    ActionMenu {
        id: pageMenu
        property int index: -1
        /** Opens it for page $i at $x, $y of $item (the right click), else
         *  under the button of the page */
        function openFor(i, item, x, y) {
            index = i
            if (item)
                popupAt(item, x, y)
            else if (pageButtons.itemAt(i))
                popupBelow(pageButtons.itemAt(i))
        }
        function rename(i) {
            index = i
            prompt.ask(qsTr("Page name"), Core.surface.pages[i].name, (name) => Core.surface.renamePage(i, name))
        }

        // what it acts on: the page (no colour, no number of its own)
        MenuHeader {
            glyph: Theme.iconGrid
            title: page.pages[pageMenu.index] ? page.pages[pageMenu.index].name : ""
        }
        ActionMenuItem {
            text: qsTr("Rename…")
            glyph: Theme.iconPen
            shown: page.editing
            onTriggered: pageMenu.rename(pageMenu.index)
        }
        ActionMenuItem {
            text: qsTr("Move left")
            glyph: Theme.iconChevronLeft
            shown: page.editing
            enabled: shown && pageMenu.index > 0
            onTriggered: { Core.surface.movePage(pageMenu.index, pageMenu.index - 1); page.currentPage = pageMenu.index - 1 }
        }
        ActionMenuItem {
            text: qsTr("Move right")
            glyph: Theme.iconChevronRight
            shown: page.editing
            enabled: shown && pageMenu.index < Core.surface.pageCount - 1
            onTriggered: { Core.surface.movePage(pageMenu.index, pageMenu.index + 1); page.currentPage = pageMenu.index + 1 }
        }
        // (barra de pestañas · ola 3) its tab after the tabs of the program
        ActionMenuItem {
            objectName: "pinPage"
            readonly property string pageUid: page.pages[pageMenu.index] ? page.pages[pageMenu.index].id : ""
            readonly property bool pinned: pageUid.length > 0 && Core.surface.pinned.indexOf(pageUid) >= 0
            text: pinned ? qsTr("Take it off the tab bar") : qsTr("Fix it on the tab bar")
            glyph: Theme.iconAnchor
            tip: qsTr("Its tab comes after the tabs of the program, on any computer: the show keeps it")
            onTriggered: page.pinWanted(pageUid, !pinned)
        }
        MenuSection { shown: page.editing }
        // (a page goes with everything on it, and there is no undo: asked first)
        ActionMenuItem {
            text: qsTr("Delete page…")
            glyph: Theme.iconTrash
            danger: true
            shown: page.editing
            onTriggered: deleteConfirm.openFor(pageMenu.index)
        }
    }

    TextPrompt { id: prompt }

    Popup {
        id: deleteConfirm
        property int index: -1
        // what goes with it: its sections, and the controls in them
        property int sections: 0
        property int controls: 0
        function countIn(node, total) {
            if (!node)
                return total
            if (node.split && node.split !== "none")
                return deleteConfirm.countIn(node.b, deleteConfirm.countIn(node.a, total))
            return { sections: total.sections + 1, controls: total.controls + Object.keys(node.items || {}).length }
        }
        function openFor(i) {
            const total = deleteConfirm.countIn(Core.surface.pages[i] ? Core.surface.pages[i].root : null,
                                                { sections: 0, controls: 0 })
            deleteConfirm.index = i
            deleteConfirm.sections = total.sections
            deleteConfirm.controls = total.controls
            deleteConfirm.open()
        }
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 440
        modal: true
        padding: 18
        onClosed: keyCatcher.forceActiveFocus()
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
        contentItem: ColumnLayout {
            spacing: 12
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Delete the page “%1”?").arg(Core.surface.pages[deleteConfirm.index] ? Core.surface.pages[deleteConfirm.index].name : "")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Its sections (%1) and the buttons, faders and dials in them (%2) are deleted with it. Ctrl+Z brings it back.")
                      .arg(deleteConfirm.sections).arg(deleteConfirm.controls)
                color: Theme.textDim
            }
            // (ola 3) fixed on the tab bar
            Text {
                objectName: "pinnedNote"
                Layout.fillWidth: true
                visible: Core.surface.pages[deleteConfirm.index] !== undefined
                         && Core.surface.pinned.indexOf(Core.surface.pages[deleteConfirm.index].id) >= 0
                wrapMode: Text.WordWrap
                text: qsTr("Its tab goes from the tab bar too.")
                color: Theme.textDim
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                AppButton { text: qsTr("Cancel"); onClicked: deleteConfirm.close() }
                AppButton {
                    text: qsTr("Delete")
                    primary: true
                    accentColor: Theme.danger
                    onClicked: { Core.surface.removePage(deleteConfirm.index); deleteConfirm.close() }
                }
            }
        }
    }
}
