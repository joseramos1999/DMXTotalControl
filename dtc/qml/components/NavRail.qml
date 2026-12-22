/*
  DMX Total Control
  NavRail.qml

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
import DMXTotalControl

/**
 * (Barra de pestañas · ola 1) The tabs of the pages on the left of the
 * window (Main.qml has it in navRail): one NavButton each, in the order of
 * this computer, and the page on screen at the end, dimmed, while it is off
 * the rail. A click opens a page and does nothing else: the tabs never move
 * under the hand by a drag. A right click or a long press opens the menu of
 * the rail («Ocultar», «Subir», «Bajar», «Pestañas ocultas», «Añadir
 * pestaña», «Personalizar la barra…», «Restablecer la barra»).
 * (Ola 3) The pages of the SHOW fixed on the rail come after the tabs of
 * the program, a block of their own (the show keeps it): «Quitar de la
 * barra» instead of «Ocultar», «Subir» and «Bajar» inside the block;
 * «Añadir pestaña» fixes a page of the SHOW or makes a new one from a
 * template («Página nueva del SHOW»).
 * When the tabs don't fit, it scrolls (wheel, finger) and keeps the page on
 * screen in sight; once it moved by itself (the page changed from a key, a
 * link) or its tabs changed, it takes no tap for 500 ms (the rule of the
 * bars, components/BarGuard.qml; not when a tap only takes away the dimmed
 * tab at its end).
 * Nothing of Core here: what it shows comes in by its properties, what is
 * wanted goes out by its signals (Main.qml decides, the locks too)
 */
Item {
    id: rail

    /** The tabs drawn, in order: { id, text, icon, hint (its keys), locked
     *  (its screen asks the password), always (never hidden), temporary (off
     *  the rail, on screen now), pinned (ola 3: a page of the SHOW fixed on
     *  the rail, after the tabs of the program) } */
    property var tabs: []
    /** The pages off the rail, in its order: { id, text, icon, fresh (an
     *  update brought it: «New») } */
    property var hiddenTabs: []
    /** (Ola 3) The pages of the SHOW not fixed on the rail, in the order of
     *  the SHOW: { id ("show:" and the ID of the page), text, icon } */
    property var showPages: []
    /** The id of the page on screen */
    property string currentId: ""
    /** The rail is not the one of a new install (its order, its hidden tabs) */
    property bool changed: false
    /** The gap between two tabs */
    readonly property int spacing: 2
    /** How tall a tab is: 66 px, less on a short window, 48 px at least
     *  (then it scrolls) */
    readonly property real buttonHeight: heightFor(tabs.length)
    /** How tall its tabs are together (from the tabs, not from their column:
     *  it is placed at the next frame, and reading it then moves the rail) */
    readonly property real contentSize: Math.max(0, tabs.length * (buttonHeight + spacing) - spacing)

    /** How tall a tab is with $n tabs on this rail */
    function heightFor(n) {
        return Math.max(48, Math.min(66, height / Math.max(1, n) - spacing))
    }

    signal pageWanted(string id)
    /** $id off the rail ($off), or back on it */
    signal hideWanted(string id, bool off)
    /** $id one place up (-1) or down (1) */
    signal moveWanted(string id, int delta)
    signal customizeWanted()
    signal resetWanted()
    /** (Ola 3) A new page of the SHOW on the rail: "blank", or a template
     *  ("stage", "effects", "mixer") */
    signal newPageWanted(string kind)
    /** The tabs that open in another window too, and $id wanted there */
    property var windowTabs: []
    signal windowWanted(string id)

    /** The tab $id drawn (null: not on the rail) */
    function tabOf(id) {
        return tabs.find(t => t.id === id) || null
    }
    /** Whether $id can go $delta places among the tabs on the rail (ola 3:
     *  those of the program, or the pages of the SHOW fixed on it) */
    function canMove(id, delta) {
        const tab = tabOf(id)
        if (tab === null || tab.temporary === true)
            return false
        const on = tabs.filter(t => !t.temporary && (t.pinned === true) === (tab.pinned === true)).map(t => t.id)
        const k = on.indexOf(id)
        return k >= 0 && k + delta >= 0 && k + delta < on.length
    }
    /** $object (of an Instantiator) the entry $index after $title in $menu */
    function insertAfter(menu, title, index, object) {
        for (let i = 0; i < menu.count; i++) {
            if (menu.itemAt(i) === title) {
                menu.insertItem(i + 1 + index, object)
                return
            }
        }
        menu.addItem(object)
    }
    /** The menu of the rail at $x, $y of $item, on the tab $id ("": the
     *  rail itself, below its tabs) */
    function openMenu(id, item, x, y) {
        menu.tabId = id
        menu.popupAt(item, x, y)
    }

    /** Taps the rail takes no more (500 ms after it moved by itself) */
    readonly property bool guarding: guard.guarding

    // (a tap on a tab changes the page: the rail doesn't scroll for it, the
    // tab tapped is in sight. Until the end of that tap, also for the tabs
    // it changes: its handler puts it back)
    property bool tapped: false
    // (the first page and the first tabs drawn: nothing moved under the hand)
    property string lastId: ""
    property string lastIds: ""
    /** A tap on the tab $id: its page, and the rail doesn't move for it */
    function tapTab(id) {
        tapped = currentId !== id
        pageWanted(id)
        // (refused, or a password asked first: no page now. From here, not
        // from the tab: leaving a page off the rail makes the tabs again,
        // and what the tab tapped asked for later goes with it)
        Qt.callLater(untap)
    }
    function untap() {
        tapped = false
    }
    onCurrentIdChanged: {
        if (!tapped && reveal() && lastId.length > 0)
            guard.arm()
        lastId = currentId
    }
    /** The ids drawn: the tabs moved when they change */
    readonly property string idsKey: tabs.map(t => t.id).join(",")
    onIdsKeyChanged: {
        if (lastIds.length > 0 && !(tapped && onlyEndWent(lastIds, idsKey)))
            guard.arm()
        lastIds = idsKey
        Qt.callLater(rail.reveal)
    }
    onHeightChanged: Qt.callLater(rail.reveal)

    /** Whether the tabs $before became $now by the dimmed tab at their end
     *  going (a tap left the page off the rail) with nothing moving under
     *  the hand: the tabs keep their height and the rail its scroll */
    function onlyEndWent(before, now) {
        if (now.length === 0 || !before.startsWith(now + ",") || before.indexOf(",", now.length + 1) >= 0)
            return false
        const n = tabs.length
        const h = heightFor(n)
        return h === heightFor(n + 1) && flick.contentY <= Math.max(0, n * (h + spacing) - spacing - flick.height) + 0.5
    }

    /** Scrolls the tab on screen into sight (and never past the last tab:
     *  a taller window, fewer tabs). @return true when it scrolled to it */
    function reveal() {
        const content = contentSize
        const end = Math.max(0, content - flick.height)
        if (flick.contentY > end)
            flick.contentY = end
        const k = tabs.findIndex(t => t.id === currentId)
        if (k < 0 || content <= flick.height)
            return false
        const top = k * (buttonHeight + spacing)
        const bottom = top + buttonHeight
        let y = flick.contentY
        if (top < y)
            y = top
        else if (bottom > y + flick.height)
            y = bottom - flick.height
        y = Math.max(0, Math.min(y, content - flick.height))
        if (Math.abs(y - flick.contentY) < 1)
            return false
        flick.contentY = y
        return true
    }

    Flickable {
        id: flick
        objectName: "tabs"
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.height
        clip: true
        interactive: rail.contentSize > height
        boundsBehavior: Flickable.StopAtBounds
        // (a finger that scrolls opens no tab)
        pressDelay: 100

        Column {
            id: column
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: rail.spacing

            Repeater {
                // (by their count: another page, lock or order changes the
                // tabs in place; only a tab more or less makes them again)
                model: rail.tabs.length
                delegate: NavButton {
                    id: tabButton
                    required property int index
                    readonly property var tab: rail.tabs[index] || ({})
                    objectName: "tab-" + (tab.id || "")
                    text: tab.text || ""
                    iconGlyph: tab.icon || ""
                    shortcutHint: tab.hint || ""
                    height: rail.buttonHeight
                    checkable: false
                    checked: rail.currentId === tab.id
                    dimmed: tab.temporary === true
                    locked: tab.locked === true
                    onClicked: rail.tapTab(tab.id)
                    onContextRequested: rail.openMenu(tab.id, tabButton, width / 2, height / 2)
                }
            }
        }
    }

    // more above or below: a fade at the edge that cuts the tabs
    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: 14
        visible: flick.contentY > 1
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.background }
            GradientStop { position: 1; color: Qt.alpha(Theme.background, 0) }
        }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 14
        visible: flick.contentY + flick.height < rail.contentSize - 1
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.alpha(Theme.background, 0) }
            GradientStop { position: 1; color: Theme.background }
        }
    }

    // a right click: the menu of the tab under it (or of the rail); a long
    // press below the tabs: the menu of the rail (on a tab, its own)
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (eventPoint) => {
            const p = column.mapFromItem(rail, eventPoint.position.x, eventPoint.position.y)
            // (the tab under it as it is drawn now; between two, the rail)
            const under = column.childAt(column.width / 2, p.y)
            rail.openMenu(under && under.tab ? under.tab.id || "" : "", rail, eventPoint.position.x, eventPoint.position.y)
        }
    }
    TapHandler {
        acceptedButtons: Qt.LeftButton
        onLongPressed: {
            const p = column.mapFromItem(rail, point.position.x, point.position.y)
            if (p.y >= column.height)
                rail.openMenu("", rail, point.position.x, point.position.y)
        }
    }

    // 500 ms without a tap once it moved by itself
    BarGuard {
        id: guard
        anchors.fill: parent
    }

    ActionMenu {
        id: menu
        objectName: "railMenu"
        /** The tab it acts on ("": the rail) */
        property string tabId: ""
        readonly property var tab: rail.tabOf(tabId)
        /** A tab on the rail (not the page off it on screen). (Not "onTab": a
         *  handler name in QML) */
        readonly property bool inRail: tab !== null && tab.temporary !== true

        MenuHeader {
            glyph: menu.tab ? menu.tab.icon : Theme.iconList
            title: menu.tab ? menu.tab.text : qsTr("Tab bar")
            subtitle: menu.tab ? (menu.tab.pinned === true ? qsTr("Page of the SHOW") : qsTr("Tab bar")) : ""
        }
        ActionMenuItem {
            objectName: "hide"
            text: qsTr("Hide")
            glyph: Theme.iconEyeSlash
            shown: menu.inRail && menu.tab.pinned !== true
            enabled: shown && menu.tab.always !== true
            hint: menu.inRail && menu.tab.always === true ? qsTr("Always on the bar") : ""
            tip: qsTr("Its key, the links and a mapping still open it; what is mapped still works")
            onTriggered: rail.hideWanted(menu.tabId, true)
        }
        // (ola 3) a page of the SHOW: its tab goes, the page stays
        ActionMenuItem {
            objectName: "unpin"
            text: qsTr("Take it off the bar")
            glyph: Theme.iconEyeSlash
            shown: menu.inRail && menu.tab.pinned === true
            tip: qsTr("The page stays in the SHOW. The pages fixed on the bar are saved with the show")
            onTriggered: rail.hideWanted(menu.tabId, true)
        }
        ActionMenuItem {
            objectName: "putBack"
            text: qsTr("Put it back on the bar")
            glyph: Theme.iconEye
            shown: menu.tab !== null && menu.tab.temporary === true
            onTriggered: rail.hideWanted(menu.tabId, false)
        }
        ActionMenuItem {
            objectName: "moveUp"
            text: qsTr("Move up")
            glyph: Theme.iconChevronUp
            shown: menu.inRail
            enabled: shown && rail.canMove(menu.tabId, -1)
            onTriggered: rail.moveWanted(menu.tabId, -1)
        }
        ActionMenuItem {
            objectName: "moveDown"
            text: qsTr("Move down")
            glyph: Theme.iconChevronDown
            shown: menu.inRail
            enabled: shown && rail.canMove(menu.tabId, 1)
            onTriggered: rail.moveWanted(menu.tabId, 1)
        }
        ActionMenuItem {
            objectName: "window"
            text: qsTr("Open in another window")
            glyph: Theme.iconWindow
            shown: menu.tab !== null && (menu.tab.pinned === true || rail.windowTabs.indexOf(menu.tabId) >= 0)
            tip: qsTr("For another screen, while this window goes on with something else")
            onTriggered: rail.windowWanted(menu.tabId)
        }
        MenuSection {
            id: hiddenTitle
            objectName: "hiddenTitle"
            title: qsTr("Hidden tabs")
            shown: rail.hiddenTabs.length > 0
        }
        // (each page off the rail: it opens)
        Instantiator {
            model: rail.hiddenTabs
            delegate: ActionMenuItem {
                required property var modelData
                objectName: "open-" + modelData.id
                text: modelData.text
                glyph: modelData.icon
                hint: modelData.fresh === true ? qsTr("New") : ""
                onTriggered: rail.pageWanted(modelData.id)
            }
            onObjectAdded: (index, object) => rail.insertAfter(menu, hiddenTitle, index, object)
            onObjectRemoved: (index, object) => menu.removeItem(object)
        }
        MenuSection {}
        ActionMenu {
            id: addMenu
            objectName: "addMenu"
            title: qsTr("Add a tab")
            glyph: Theme.iconPlus
            Instantiator {
                model: rail.hiddenTabs
                delegate: ActionMenuItem {
                    required property var modelData
                    objectName: "add-" + modelData.id
                    text: modelData.text
                    glyph: modelData.icon
                    hint: modelData.fresh === true ? qsTr("New") : ""
                    onTriggered: rail.hideWanted(modelData.id, false)
                }
                onObjectAdded: (index, object) => addMenu.insertItem(index, object)
                onObjectRemoved: (index, object) => addMenu.removeItem(object)
            }
            // (ola 3) a page of the SHOW: fixed on the rail, at the end
            MenuSection {
                id: showPagesTitle
                objectName: "showPagesTitle"
                title: qsTr("Pages of the SHOW")
                shown: rail.showPages.length > 0
            }
            Instantiator {
                model: rail.showPages
                delegate: ActionMenuItem {
                    required property var modelData
                    objectName: "add-" + modelData.id
                    text: modelData.text
                    glyph: modelData.icon
                    onTriggered: rail.hideWanted(modelData.id, false)
                }
                onObjectAdded: (index, object) => rail.insertAfter(addMenu, showPagesTitle, index, object)
                onObjectRemoved: (index, object) => addMenu.removeItem(object)
            }
            // ... a new one, on the rail and on screen
            MenuSection { objectName: "newPageTitle"; title: qsTr("New page of the SHOW") }
            ActionMenuItem {
                objectName: "new-blank"
                text: qsTr("Blank page")
                glyph: Theme.iconPen
                tip: qsTr("Built in the SHOW, in edit mode")
                onTriggered: rail.newPageWanted("blank")
            }
            ActionMenuItem {
                objectName: "new-stage"
                text: qsTr("Stage manager")
                glyph: Theme.iconClock
                tip: qsTr("The clock, a countdown, notes and what is playing")
                onTriggered: rail.newPageWanted("stage")
            }
            ActionMenuItem {
                objectName: "new-effects"
                text: qsTr("Special effects")
                glyph: Theme.iconFire
                tip: qsTr("Arm them, the show stop and the fade to black, and the scenes that fire them")
                onTriggered: rail.newPageWanted("effects")
            }
            ActionMenuItem {
                objectName: "new-mixer"
                text: qsTr("Mixer")
                glyph: Theme.iconSliders
                tip: qsTr("The live mixer, the grand master and the masters of the groups")
                onTriggered: rail.newPageWanted("mixer")
            }
            ActionMenuItem {
                objectName: "new-palettes"
                text: qsTr("Palettes")
                glyph: Theme.iconPalette
                tip: qsTr("The palettes in big buttons and the fixture groups above: put one on or take it off live")
                onTriggered: rail.newPageWanted("palettes")
            }
        }
        ActionMenuItem {
            objectName: "customize"
            text: qsTr("Customize the bar…")
            glyph: Theme.iconSliders
            onTriggered: rail.customizeWanted()
        }
        ActionMenuItem {
            objectName: "reset"
            text: qsTr("Reset the bar")
            glyph: Theme.iconUndo
            enabled: rail.changed
            tip: qsTr("The tabs as when the program was installed")
            onTriggered: rail.resetWanted()
        }
    }
}
