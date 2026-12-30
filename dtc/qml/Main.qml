/*
  DMX Total Control
  Main.qml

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
import "components/toastqueue.js" as ToastQueue
import "components/opennotice.js" as OpenNotice
import "components/devicetoasts.js" as DeviceToasts
import "components/railorder.js" as RailOrder

ThemedWindow {
    id: window

    width: 1440
    height: 900
    minimumWidth: 1100
    minimumHeight: 680
    visible: true
    // (Parte 2 · prueba, w7: a test copy, --profile, says so in its title and
    // after the version, never mistaken for the program)
    title: (Core.modified ? "● " : "") + Core.showTitle + " — " + Core.appName
           + (Core.testCopy ? " " + qsTr("(test)") : "")

    /* Pages, in navigation order */
    readonly property int pageLive: 0
    readonly property int pageShow: 1
    readonly property int pageProgram: 2
    readonly property int pageScenes: 3
    readonly property int pagePatch: 4
    readonly property int pageFixtures: 5
    readonly property int pageOutputs: 6
    readonly property int pageMappings: 7
    readonly property int pageOptions: 8
    // (appended: the --page numbers and F1-F9 stay; the menu shows it after Show)
    readonly property int pagePlaybacks: 9
    // (barra de pestañas · ola 5, appended: --page 10; no F key, none is free)
    readonly property int pageMonitor: 10
    // (barra de pestañas · ola 6, appended: --page 11; no F key either)
    readonly property int pagePlan: 11
    /** Program on screen: whole, or only its plan (the same page) */
    readonly property bool programShown: currentPage === pageProgram || currentPage === pagePlan

    property int currentPage: pageLive
    /** (barra de pestañas · ola 1) The pages of the program, in the order of
     *  a new rail: their id (the rail of this computer, --page by name, the
     *  page at startup), their tab, their F key (on its page wherever the tab
     *  is, also off the rail), the lock of their screen ("program", "setup";
     *  "": never locked), their page of the manual (F12) and always (the
     *  one never hidden: Options, the way back to the list of the tabs).
     *  A new page takes the next index (its child of pageStack, --page) and
     *  a row here (utility: true, a tab an update brings: it comes hidden,
     *  «New»; components/railorder.js) */
    readonly property var pageTable: [
        { id: "live", page: pageLive, text: qsTr("Live"), icon: Theme.iconGrid, key: "F1", screen: "", manual: "directo" },
        { id: "show", page: pageShow, text: qsTr("Show"), icon: Theme.iconPlay, key: "F2", screen: "", manual: "show" },
        // (the playbacks always play; what changes them checks the "program" lock)
        { id: "playbacks", page: pagePlaybacks, text: qsTr("Playbacks"), icon: Theme.iconStepForward, key: "F10", screen: "", manual: "playbacks" },
        { id: "program", page: pageProgram, text: qsTr("Program"), icon: Theme.iconSliders, key: "F3", screen: "program", manual: "programar" },
        { id: "scenes", page: pageScenes, text: qsTr("Scenes"), icon: Theme.iconWand, key: "F4", screen: "program", manual: "escenas" },
        { id: "patch", page: pagePatch, text: qsTr("Patch"), icon: Theme.iconLight, key: "F5", screen: "setup", manual: "patch" },
        { id: "fixtures", page: pageFixtures, text: qsTr("Fixtures"), icon: Theme.iconPen, key: "F6", screen: "setup", manual: "fixtures" },
        { id: "outputs", page: pageOutputs, text: qsTr("Outputs"), icon: Theme.iconPlug, key: "F7", screen: "setup", manual: "salidas" },
        { id: "mappings", page: pageMappings, text: qsTr("Mappings"), icon: Theme.iconTarget, key: "F8", screen: "setup", manual: "mapeos" },
        // (ola 5: only to look at, so never locked; an update brings it: off
        // the rail, «New», until it is put on it)
        { id: "monitor", page: pageMonitor, text: qsTr("Monitor"), icon: Theme.iconChart, key: "", screen: "", manual: "monitor", utility: true },
        // (ola 6: the plan of Program, as wide as the page)
        { id: "plan", page: pagePlan, text: qsTr("Plan"), icon: Theme.iconLocate, key: "", screen: "program", manual: "programar", utility: true },
        { id: "options", page: pageOptions, text: qsTr("Options"), icon: Theme.iconGear, key: "F9", screen: "setup", manual: "opciones", always: true }
    ]
    /** The row of $page in pageTable (null: none) */
    function pageEntry(page) {
        return pageTable.find(p => p.page === page) || null
    }
    /** The index of the page $id ("live", "patch"…; -1: none). Also main.cpp
     *  (--page by name) */
    function pageOfId(id) {
        const p = pageTable.find(e => e.id === id)
        return p ? p.page : -1
    }
    function idOfPage(page) {
        const p = pageEntry(page)
        return p ? p.id : ""
    }
    /* The top bar on smaller screens: icons for Save as and the running
       count, a shorter grand master; narrow: Blackout and Stop all too.
       (With the button of the special effects, from a wider window: at
       1600 «Stop all» went off its edge in Spanish and French, armed) */
    readonly property bool compactBar: width < (Core.safety.hasProtected || Core.safety.armed ? 1700 : 1600)
    /* (the button of the special effects, in a show that has some, needs
       its room: narrow from a wider window. 1450: German, French and
       Spanish fit from there with show mode on and something running) */
    readonly property bool narrowBar: width < (Core.safety.hasProtected || Core.safety.armed ? 1450 : 1300)
    /** Narrower still (towards the minimum width) with the button of the
     *  special effects: the running count goes and the grand master is shorter */
    readonly property bool tightBar: width < 1200
    /** (Parte 2 · 5) The health pilot, on the logo and the title of the top
     *  bar (Core.health): "ok" (a green dot), "warning" (amber), "error"
     *  (the red of the danger banners) */
    readonly property string healthLevel: Core.health.level
    readonly property color pilotFill: healthLevel === "error" ? Theme.fill(Theme.danger)
                                     : healthLevel === "warning" ? Qt.alpha(Theme.warning, 0.18) : "transparent"
    readonly property color pilotText: healthLevel === "error" ? Theme.textOn(Theme.fill(Theme.danger))
                                     : Theme.readableOn(Theme.warning, Theme.surface)
    /** (Parte 2 · 5) The width of the title column: the normal title's (the
     *  name of the program, the line of the show), with some room by bar
     *  mode for what the pilot says in its place. Never the pilot's own
     *  text: the file buttons never move when it speaks. (w5fix) With the
     *  SHOW locked there are no file buttons: their room too, where the
     *  operator reads the pilot */
    readonly property int titleRoom: Math.ceil(Math.max(appNameMetrics.advanceWidth, showLine.implicitWidth,
                                                        tightBar ? 110 : narrowBar ? 150 : compactBar ? 180 : 220)
                                               + (locked ? fileButtons.implicitWidth + barRow.spacing : 0))
    TextMetrics {
        id: appNameMetrics
        text: Core.appName
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontNormal
        font.weight: Font.Bold
    }
    /** The pilot flashes three times on a new problem or a level up (never
     *  a blinking that goes on: a dark venue) */
    property real pilotFlash: 1
    property int pilotSerial: -1
    SequentialAnimation {
        id: pilotFlashRun
        loops: 3
        NumberAnimation { target: window; property: "pilotFlash"; to: 0.35; duration: 200 }
        NumberAnimation { target: window; property: "pilotFlash"; to: 1; duration: 200 }
    }
    /** Developer option --scene: open the Scenes page on this scene */
    property int startScene: -1
    onStartSceneChanged: if (startScene >= 0) { scenesPage.select(startScene); currentPage = pageScenes }
    /** Developer option --cue-select: the cues selected in the cuelist open in Scenes */
    property var startCueSelection: []
    onStartCueSelectionChanged: scenesPage.selectCues(startCueSelection)
    /** Developer option --edit-show: the Show page in edit mode, with a control selected */
    /** Developer option --play: the Outputs page shows the DMX levels */
    property bool showLevels: false
    /** Developer option --mixer: the Live page shows the mixer */
    property bool showMixer: false
    /** The Program page on the FX (developer option --fx, and Scenes › New › FX) */
    property bool showFx: false
    property bool showPalettes: false
    /** Developer option --fx-import: the FX of the Program page importing this library of FX macros */
    property url startFxImport
    property bool showKeypad: false
    /** Developer option --record: the record dialog of the Program page */
    property bool showRecord: false
    /** Developer options --pb-assign and --pb-record: the Playbacks page with the scenes to assign, Record armed */
    property bool showPlaybackAssign: false
    onShowPlaybackAssignChanged: playbacksPage.assignOpen = showPlaybackAssign
    property bool armPlaybackRecord: false
    onArmPlaybackRecordChanged: playbacksPage.recordArmed = armPlaybackRecord
    /** Developer option --pb-dialog: a menu or dialog of the Playbacks page (kind:slot) */
    /** Developer options --guide and --help-page: the guide on a step, the manual on a page */
    property int startGuide: -1
    onStartGuideChanged: if (startGuide >= 0) { firstSteps.start(); firstSteps.go(startGuide) }
    property string startHelp: ""
    onStartHelpChanged: if (startHelp.length > 0) helpPanel.show(startHelp)
    property string startPlaybackDialog: ""
    onStartPlaybackDialogChanged: { currentPage = pagePlaybacks; playbacksPage.devOpen(startPlaybackDialog) }
    /** Developer options --crash-report and --crash-ui (Parte 2 · 2): «Contar
     *  el fallo» on a log; a step of the start after a crash */
    property string startCrashReport: ""
    onStartCrashReportChanged: crashReportDialog.openFor(startCrashReport)
    property string startCrashStep: ""
    onStartCrashStepChanged: window.crashStep(startCrashStep)
    /** Developer option --versions (Parte 2 · 3a): the ▾ of Open open on
     *  «Previous versions» */
    property bool startVersions: false
    onStartVersionsChanged: if (startVersions) Qt.callLater(window.openVersionsMenu)
    /** Developer option --check (Parte 2 · 6): the panel «Revisión del
     *  montaje» open at start */
    property bool startCheck: false
    onStartCheckChanged: if (startCheck) Qt.callLater(window.openSetupCheck)
    /** Developer option --mapping: the Mappings page with a mapping selected */
    property int startMapping: -1
    onStartMappingChanged: { mappingsPage.selectedId = startMapping; currentPage = pageMappings }
    /** Developer option --patch-view: a view or a dialog of the Patch page */
    property string startPatchView: ""
    onStartPatchViewChanged: { patchPage.devOpen(startPatchView); currentPage = pagePatch }
    /** Developer options --patch-import and --patch-import-pick: the preview of a patch import */
    property bool startPatchImportPick: false
    property url startPatchImport: ""
    onStartPatchImportChanged: { currentPage = pagePatch; patchPage.devImport(startPatchImport, startPatchImportPick) }
    property string startEditShow: ""
    onStartEditShowChanged: {
        let parts = startEditShow.split(":")
        showPage.currentPage = parts.length > 1 ? parseInt(parts[0]) : 0
        showPage.editing = true
        // page:section, or page:section:cell
        if (parts.length > 2)
            showPage.selectCell(parts[1], parseInt(parts[2]))
        else
            showPage.selectSection(parts[parts.length - 1])
        currentPage = pageShow
    }
    // screen lock: the screens that need the password to be opened (their
    // row of pageTable: never by their number)
    function screenOf(page) {
        const p = pageEntry(page)
        return p ? p.screen : ""
    }
    // the setup locked: no other show can be opened
    readonly property bool setupLocked: Core.settings.lockedScreens.indexOf("setup") >= 0
    function pageLocked(page) {
        let s = screenOf(page)
        return s.length > 0 && Core.settings.lockedScreens.indexOf(s) >= 0
    }
    /** Go to a page; a locked one asks the password and unlocks everything */
    function goTo(page) {
        if (pageLocked(page)) {
            lockDialog.openUnlock(() => { Core.settings.lockedScreens = []; window.currentPage = page })
            return
        }
        currentPage = page
    }
    /** The page $id, as goTo (a locked one asks the password). (Ola 3)
     *  "show": the SHOW on a page not fixed on the rail (openShowTab);
     *  "show:" and the ID of a page of the SHOW fixed on it: that page */
    function goToId(id) {
        if (id.startsWith("show:")) {
            openPinned(id.substring(5))
            return
        }
        if (id === "show") {
            openShowTab()
            return
        }
        const page = pageOfId(id)
        if (page >= 0)
            goTo(page)
    }

    /* (barra de pestañas · ola 1) The rail of the pages on this computer
       (Core.settings.railOrder, railHidden; components/railorder.js): its
       order, the pages off it, the one on screen at its end while it is off
       it. Hiding is not locking: F1-F10, Ctrl+1…9 and the links still
       open a page off the rail */
    readonly property string shownId: idOfPage(shownPage)
    // (ola 2) the LED of «Ir a una pestaña»: on while its page is on screen
    Binding { target: Core.mapping; property: "shownPage"; value: window.shownId }

    /* (barra de pestañas · ola 3) The pages of the SHOW fixed on the rail
       (Core.surface.pinned: their IDs in the order of their tabs; saved with
       the show, not on this computer): their tabs ("show:" and the ID) after
       the tabs of the program, so these keep their places from a show to
       another. The tab «Show» is then the SHOW on its other pages */
    readonly property var railPinned: Core.surface.pinned.map(uid => "show:" + uid)
    /** The ID of the page the SHOW shows (on screen or not) */
    readonly property string showPageId: {
        const p = Core.surface.pages[showPage.currentPage]
        return p ? p.id : ""
    }
    /** The SHOW on screen, on a page fixed on the rail: its tab lit, not «Show» */
    readonly property bool shownPinned: shownPage === pageShow && Core.surface.pinned.indexOf(showPageId) >= 0
    /** The tab lit on the rail */
    readonly property string railShownId: shownPinned ? "show:" + showPageId : shownId
    /** The last page shown of the ones not fixed on the rail: where «Show»
     *  goes back to */
    property string lastFreePage: ""
    onShowPageIdChanged: if (showPageId.length > 0 && Core.surface.pinned.indexOf(showPageId) < 0) lastFreePage = showPageId
    /** The tabs of the rail, the pages of the SHOW fixed on it too (Ctrl+1…9) */
    readonly property var railIds: RailOrder.visible(pageTable, Core.settings.railOrder, Core.settings.railHidden).concat(railPinned)
    /** The tab of the page $uid of the SHOW fixed on the rail */
    function pinnedTab(uid) {
        const p = Core.surface.pages.find(e => e.id === uid)
        return { id: "show:" + uid, text: p ? p.name : "", icon: Theme.iconPlay, hint: tabKeys("show:" + uid), locked: false,
                 always: false, temporary: false, pinned: true }
    }
    /** The pages of the SHOW not fixed on the rail («Añadir pestaña») */
    readonly property var railShowPages: Core.surface.pages.filter(p => Core.surface.pinned.indexOf(p.id) < 0)
                                                     .map(p => ({ id: "show:" + p.id, text: p.name, icon: Theme.iconPlay }))
    /** The pages of the SHOW in «Personalizar la barra»: the ones fixed on
     *  the rail first, in the order of their tabs, then the others */
    readonly property var railShowRows: {
        const pinned = Core.surface.pinned
        const fixed = pinned.map((uid, k) => {
            const tab = pinnedTab(uid)
            return { id: tab.id, text: tab.text, icon: tab.icon, hint: tab.hint, always: false, on: true, fresh: false,
                     canUp: k > 0, canDown: k < pinned.length - 1 }
        })
        return fixed.concat(railShowPages.map(p => ({ id: p.id, text: p.text, icon: p.icon, hint: "", always: false, on: false,
                                                       fresh: false, canUp: false, canDown: false })))
    }
    /** The page $uid of the SHOW fixed on the rail, on screen (its tab) */
    function openPinned(uid) {
        const k = Core.surface.pageIndex(uid)
        if (k < 0)
            return
        showPage.currentPage = k
        currentPage = pageShow
    }
    /** The tab «Show» (F2, its tab, Ctrl+1…9, a mapping): the SHOW on a page
     *  not fixed on the rail (the one it shows; else the last of them shown;
     *  else the first); every page fixed: as it is */
    function openShowTab() {
        const pinned = Core.surface.pinned
        if (pinned.indexOf(showPageId) >= 0) {
            const pages = Core.surface.pages
            let k = pages.findIndex(p => p.id === lastFreePage && pinned.indexOf(p.id) < 0)
            if (k < 0)
                k = pages.findIndex(p => pinned.indexOf(p.id) < 0)
            if (k >= 0)
                showPage.currentPage = k
        }
        currentPage = pageShow
    }
    /** A change of the pages of the SHOW fixed on the rail ($change()): the
     *  show changes, so with the setup or the SHOW locked, the password first
     *  (it unlocks every screen) */
    function changePinned(change) {
        whenUnlocked(["setup", "show"], change)
    }
    /** «Añadir pestaña › Página nueva del SHOW»: $kind "blank" (in edit
     *  mode) or a template ("stage", "effects", "mixer", ola 4 "palettes"),
     *  made, fixed on the rail and on screen */
    function newShowPage(kind) {
        changePinned(() => {
            const k = kind === "blank" ? Core.surface.addPage("") : Core.surface.addTemplatePage(kind)
            if (k < 0)
                return
            Core.surface.setPinned(Core.surface.pageId(k), true)
            showPage.currentPage = k
            currentPage = pageShow
            if (kind === "blank")
                showPage.editing = true
        })
    }
    /** The keys of the tab $id: its F key, and Ctrl+1…Ctrl+9 by its place
     *  on the rail */
    function tabKeys(id) {
        const p = pageTable.find(e => e.id === id)
        const n = railIds.indexOf(id)
        const keys = []
        if (p && p.key.length > 0)
            keys.push(p.key)
        if (n >= 0 && n < 9)
            keys.push(qsTr("Ctrl+%1").arg(n + 1))
        return keys.join("  ·  ")
    }
    readonly property var railTabs: RailOrder.withPinned(RailOrder.tabs(pageTable, Core.settings.railOrder, Core.settings.railHidden,
                                                                        shownPinned ? "" : shownId), railPinned).map(t => {
        if (t.pinned === true)
            return pinnedTab(t.id.substring(5))
        const p = pageTable.find(e => e.id === t.id)
        return { id: t.id, text: p.text, icon: p.icon, hint: tabKeys(t.id), locked: pageLocked(p.page),
                 always: p.always === true, temporary: t.temporary }
    })
    readonly property var railOff: {
        const fresh = RailOrder.fresh(pageTable, Core.settings.railOrder)
        return RailOrder.offRail(pageTable, Core.settings.railOrder, Core.settings.railHidden).map(id => {
            const p = pageTable.find(e => e.id === id)
            return { id: id, text: p.text, icon: p.icon, fresh: fresh.indexOf(id) >= 0 }
        })
    }
    /** The rail is not the one of a new install: «Restablecer la barra» */
    readonly property bool railCustomized: RailOrder.changed(pageTable, Core.settings.railOrder, Core.settings.railHidden)
    /** The rows of «Personalizar la barra»: every page in the order of the rail */
    readonly property var railRows: {
        const saved = Core.settings.railOrder
        const hidden = Core.settings.railHidden
        const fresh = RailOrder.fresh(pageTable, saved)
        return RailOrder.order(pageTable, saved).filter(id => pageOfId(id) >= 0).map(id => {
            const p = pageTable.find(e => e.id === id)
            return { id: id, text: p.text, icon: p.icon, hint: tabKeys(id), always: p.always === true,
                     on: !RailOrder.isHidden(pageTable, saved, hidden, id), fresh: fresh.indexOf(id) >= 0,
                     canUp: RailOrder.canMove(pageTable, saved, hidden, id, -1),
                     canDown: RailOrder.canMove(pageTable, saved, hidden, id, 1) }
        })
    }
    /** A change of the rail ($change() gives its new { order, hidden }): with
     *  the setup locked, its password first (and, as every unlock, every
     *  screen unlocked) */
    function changeRail(change) {
        window.whenSetupUnlocked(() => {
            const rail = change()
            Core.settings.setRail(rail.order, rail.hidden)
        })
    }
    function hideTab(id, off) {
        // (ola 3) a page of the SHOW: fixed on the rail or not (the show)
        if (id.startsWith("show:")) {
            changePinned(() => Core.surface.setPinned(id.substring(5), !off))
            return
        }
        changeRail(() => RailOrder.setHidden(pageTable, Core.settings.railOrder, Core.settings.railHidden, id, off))
    }
    function moveTab(id, delta) {
        if (id.startsWith("show:")) {
            changePinned(() => Core.surface.movePinned(id.substring(5), delta))
            return
        }
        changeRail(() => RailOrder.move(pageTable, Core.settings.railOrder, Core.settings.railHidden, id, delta))
    }
    function resetRail() {
        changeRail(() => ({ order: [], hidden: [] }))
    }
    /** «Personalizar la barra» (the menu of the rail, Options) */
    function customizeRail() {
        window.whenSetupUnlocked(() => railDialog.open())
    }
    /** Ctrl+1…Ctrl+9: the tab $n of the rail (0: the first), as a click on it */
    function goToTab(n) {
        const id = RailOrder.nth(pageTable, Core.settings.railOrder, Core.settings.railHidden, n, railPinned)
        if (id.length > 0)
            goToId(id)
    }
    /** (barra de pestañas · ola 2) «Ir a una pestaña» from a control (a pad,
     *  a key, OSC, DMX; never the SHOW, the phone or a cue): never the
     *  password (a locked screen: a notice); nothing in the kiosk, nor with
     *  a dialog or a menu open (no page changes behind it), nor for a page
     *  this version doesn't have */
    function padGoTo(id) {
        const page = pageOfId(id)
        if (page < 0 || locked || Core.mapping.dialogOpen(window))
            return
        if (pageLocked(page)) {
            showMessage(qsTr("%1: its screen is locked (a control never asks for the password)").arg(pageEntry(page).text),
                        false, "padLocked", true)
            return
        }
        // (ola 3) «Show»: as its tab, the SHOW on a page not fixed on the rail
        if (page === pageShow)
            openShowTab()
        else
            currentPage = page
    }
    /** (Barra de pestañas · ola 3) «Página del SHOW» from a control (a pad, a
     *  key, OSC, DMX; never the SHOW, the phone or a cue): that page on the
     *  SHOW, also in the kiosk, and the SHOW on screen; nothing with a dialog
     *  or a menu open (no page changes behind it), nor for a page deleted */
    function padShowPage(uid) {
        const k = Core.surface.pageIndex(uid)
        if (k < 0 || Core.mapping.dialogOpen(window))
            return
        showPage.currentPage = k
        if (!locked)
            currentPage = pageShow
    }
    /** The page at startup of the setting $start ("": Live; "last": $last; an
     *  id): Live when it is no page of this version or its screen is locked
     *  (never a password at start) */
    function startPageOf(start, last) {
        const page = pageOfId(start === "last" ? last : start)
        return page < 0 || pageLocked(page) ? pageLive : page
    }
    /** The page shown now, for «La última que usé» (only while that is the
     *  page at startup: no write on every page otherwise; never the kiosk) */
    function rememberPage() {
        if (Core.settings.startPage === "last" && !locked)
            Core.settings.lastPage = idOfPage(currentPage)
    }
    onCurrentPageChanged: rememberPage()
    /** The page $id ("live", "show", "show:" and the ID of a page of the SHOW,
     *  "playbacks", "monitor") in the second window; not from the kiosk */
    function openInWindow(id) {
        if (window.locked)
            return
        if (id.startsWith("show:"))
            secondWindow.openOn("show", id.substring(5))
        else
            secondWindow.openOn(id, id === "show" ? showPageId : "")
    }
    /** Developer (--second): the second window on this page */
    property string startSecond: ""
    onStartSecondChanged: secondWindow.openOn(startSecond, "", true)
    readonly property alias otherWindow: secondWindow
    SecondWindow {
        id: secondWindow
        home: at(window.Screen)
        locked: window.locked
        pages: window.pageTable.filter(p => ["show", "live", "playbacks", "monitor"].indexOf(p.id) >= 0)
        onSceneWanted: (id, edit) => {
            if (window.locked)
                return
            if (edit)
                Core.programmer.loadScene(id)
            else
                scenesPage.select(id)
            window.goTo(edit ? window.pageProgram : window.pageScenes)
            window.raise()
            window.requestActivate()
        }
    }

    Connections {
        target: Core.settings
        function onLockChanged() { if (window.pageLocked(window.currentPage)) window.currentPage = window.pageLive }
        // («La última que usé» chosen: the page on screen now, Options)
        function onStartupChanged() { window.rememberPage() }
        // (show mode off on the battery: its banner goes, a message says it)
        function onLiveSafetyChanged() { window.tellPower() }
    }

    /** Show page lock: no navigation, no editing. Locking it (the kiosk, also
     *  at startup) turns the show mode on; unlocking leaves it on */
    property bool locked: false
    onLockedChanged: {
        if (locked) {
            Core.mapping.learnMode = false
            Core.settings.showMode = true
        }
    }
    property bool closeConfirmed: false
    /** Show mode: the button to close was held, for the close that comes
     *  next (the unsaved changes are asked then) */
    property bool holdPassed: false
    /** The notice of USB selective suspend was hidden (until the next start) */
    property bool usbNoticeHidden: false

    /** The toasts: the one on screen and the ones that wait their turn
     *  (components/toastqueue.js) */
    property var toastQueue: ToastQueue.create()
    /** A message at the bottom of the window ($isError: red, longer). One
     *  with the same $key (optional: a device, a problem) replaces its own,
     *  on screen or waiting. Messages that come together (a show that
     *  opens: its parks, its special effects, its mappings on Pause) show
     *  together, one under the other; one that comes later waits until the
     *  one on screen was read (1.5 s, an error 4 s; an error is never
     *  replaced by an information), at most 4 waiting. $isWarning (w3fix):
     *  the warning colour, as long as an error (the show saved without its
     *  previous version). $isLong (w4fix): an information as long as an
     *  error, in its colour (what a show says once when it opens on a live
     *  page, never said again there) */
    function showMessage(text, isError, key, isWarning, isLong) {
        ToastQueue.add(toastQueue, text, !!isError, key || "", Date.now(), !!isWarning, !!isLong)
        updateToast()
    }
    /** Its ×: the next one, if any, at once */
    function closeToast() {
        ToastQueue.close(toastQueue, Date.now())
        updateToast()
    }
    /** (w2fix) While the dialog of the start after a crash (or of the copy)
     *  is answered, the messages wait; let go, they show together */
    function holdToasts() {
        ToastQueue.hold(toastQueue)
        updateToast()
    }
    function releaseToasts() {
        ToastQueue.release(toastQueue, Date.now())
        updateToast()
        // (w4a: what the show open says on a live page, after them)
        tellOpenNotice()
        // (Parte 2 · 6: and what the check of the setup found grave)
        tellCheckNotice()
        // (Parte 2 · 4, D3: and a new MIDI controller offered meanwhile)
        tellControllerOffer()
    }
    function updateToast() {
        toast.text = ToastQueue.text(toastQueue)
        toast.isError = ToastQueue.isError(toastQueue)
        toast.isWarning = ToastQueue.isWarning(toastQueue)
        toast.visible = ToastQueue.visible(toastQueue)
        // (its time, or the moment the next one may take its place)
        const wait = ToastQueue.nextCheck(toastQueue, Date.now())
        if (wait < 0) {
            toastTimer.stop()
        } else {
            toastTimer.interval = Math.max(1, wait)
            toastTimer.restart()
        }
    }

    /** Save (Ctrl+S, the button, «Save» of «Save changes?»); an untitled
     *  show (a version open too) goes through Save as */
    function saveOrAsk(then) {
        if (Core.fileName.length === 0)
            saveAs(then)
        else
            runSave(() => Core.saveShow(), then)
    }
    /** Parte 2 · 3a: every Save goes here ($attempt: Core.saveShow(...),
     *  Core.restoreVersion(); $then: what comes after it; $done: what the
     *  message says). Over a file a newer DMX Total Control saved with parts
     *  this one doesn't know it asks first («Save over “EDC”?»), and the same
     *  Save is done again once confirmed */
    function runSave(attempt, then, done) {
        if (attempt()) {
            // (key "save": the note of its previous version takes its place)
            showMessage(done || qsTr("Show saved"), false, "save")
            if (then) then()
            return true
        }
        if (Core.saveNeedsConfirmation)
            overwriteDialog.ask(attempt, then, done)
        else
            showMessage(Core.lastError, true)
        return false
    }
    /** Save as (Ctrl+Shift+S, its button, an untitled show). A version open:
     *  in its show's folder with its title («EDC (versión …)»); $proposed:
     *  that file instead (another name for a show of a newer version) */
    function saveAs(then, proposed) {
        saveDialog.then = then || null
        const url = proposed !== undefined && proposed !== null && proposed.toString().length > 0
                  ? proposed : Core.saveAsUrl()
        const text = url.toString()
        if (text.length === 0) {
            // (a name proposed before is not proposed again)
            if (saveDialog.proposing)
                saveDialog.selectedFile = ""
            saveDialog.proposing = false
            saveDialog.start()
            return
        }
        saveDialog.proposing = true
        saveDialog.selectedFile = url
        saveDialog.currentFolder = text.substring(0, text.lastIndexOf("/"))
        saveDialog.open()
    }

    function openShow(url) {
        if (Core.openShow(url))
            showMessage(qsTr("Opened %1").arg(Core.showTitle) + qlcCueListsHint())
        else
            showMessage(Core.lastError, true)
    }
    /** Parte 2 · 3a: a previous version (Open ▾ › Previous versions): it
     *  replaces the show open, untitled; its show's file is never touched */
    function openVersion(url) {
        if (Core.openVersion(url))
            showMessage(qsTr("Opened %1").arg(Core.showTitle))
        else
            showMessage(Core.lastError, true)
    }
    /** «Open the current show»: the show the version open comes from */
    function openOriginal() {
        whenSaved(() => {
            if (Core.openOriginal())
                showMessage(qsTr("Opened %1").arg(Core.showTitle) + qlcCueListsHint())
            else
                showMessage(Core.lastError, true)
        }, "open")
    }
    /** The name of the show the version open comes from («EDC») */
    function versionShowName() {
        const path = Core.versionOf
        return path.substring(path.lastIndexOf("/") + 1).replace(/\.qxw$/i, "")
    }
    /** When a version was saved, as said in a sentence: «de ayer 23:15» */
    function versionWhen(time) {
        if (!time || isNaN(time.getTime()))
            return ""
        const hm = time.toLocaleTimeString(Qt.locale(), "HH:mm")
        const day = new Date(time.getFullYear(), time.getMonth(), time.getDate())
        const now = new Date()
        const today = new Date(now.getFullYear(), now.getMonth(), now.getDate())
        const days = Math.round((today.getTime() - day.getTime()) / 86400000)
        if (days === 0)
            return qsTr("from today %1").arg(hm)
        if (days === 1)
            return qsTr("from yesterday %1").arg(hm)
        return qsTr("from %1, %2").arg(time.toLocaleDateString(Qt.locale(), "d MMM yyyy")).arg(hm)
    }
    /** The show open saved by a newer version: another name proposed for it
     *  beside it, «EDC (1.2.0).qxw» (the warning bar's Save as) */
    function newerSaveAsUrl() {
        if (Core.fileName.length === 0)
            return Core.saveAsUrl()
        const numbers = String(Core.appVersion).match(/\d+(\.\d+)*/)
        const base = Core.fileName.replace(/\.qxw$/i, "")
        return Core.localFileUrl(base + " (" + (numbers ? numbers[0] : Core.appVersion) + ").qxw")
    }
    /** The bars of a show of a newer version hidden (×), until another show */
    property bool newerVersionHidden: false
    property bool newerFormatHidden: false
    /** (w3fix) When «Understood» hid the danger bar, and when the version
     *  bar came: for 500 ms after either, its buttons (now where the hand
     *  was) don't take the second tap of a quick double tap (w4fix: nor the
     *  × and «Save as…» of the bar of a newer show) */
    property double newerSafetyAcknowledgedAt: 0
    property double versionBarShownAt: 0
    /** (Parte 2 · 6, w6fix) When a side panel (the check, the manual) was
     *  asked to close: its × is over the × of the top bar, and a click lets
     *  the panel go through while it slides out */
    property double sidePanelClosedAt: 0
    function barsGuarded() {
        const now = Date.now()
        return now - newerSafetyAcknowledgedAt < 500 || now - versionBarShownAt < 500 || now - sidePanelClosedAt < 500
    }
    /** (w6fix) When the bar of the check came (3 s after the show, by
     *  itself: under the hand) */
    property double checkBarShownAt: 0
    function checkBarGuarded() {
        return window.barsGuarded() || Date.now() - window.checkBarShownAt < 500
    }
    /** (w10a) A bar above the pages closed by hand ($bar: its × that made it
     *  go, a button of its own that makes it go): the page under the bars
     *  takes no press for 500 ms (pageGuard). It moved up under the hand, and
     *  the second tap of a quick double tap would hit what is there now (a
     *  button of the SHOW). (w10fix) Only when $bar went at that click: held
     *  a moment in its place («Understood», «Back» on a live page) or behind
     *  a dialog that asks first (the password, «Save changes?», the hold of
     *  show mode), nothing moved under the hand, and the next tap reaches the
     *  page. Never for a bar that comes or goes by itself, with a key, a pad,
     *  the phone or a change of page: no tap of the show is lost to it. Nor
     *  for the show stop released by its hold: its press ends with the bar,
     *  so the finger lifted clicks nothing, and what follows a show stop is
     *  never held back. The bars that moved guard themselves (StatusBanner,
     *  components/BarGuard.qml) */
    function barClosedByHand(bar) {
        pageGuard.closedByHand(bar)
    }
    /** What the bars of a version open and of a show of a newer version say
     *  (w4a: the toast of a live page says the same) */
    function versionText() {
        return qsTr("Version of “%1” %2 · the show file hasn't been touched")
               .arg(window.versionShowName()).arg(window.versionWhen(Core.versionTime))
    }
    function newerFormatText() {
        // (w3fix: a Creator without its version: said without it)
        return Core.newerShowVersion.length > 0
               ? qsTr("“%1” was saved with DMX Total Control %2 (this is %3) and has parts this version doesn't know: saving over it drops them")
                 .arg(Core.showTitle).arg(Core.newerShowVersion).arg(Core.appVersion)
               : qsTr("“%1” was saved with a newer version of DMX Total Control (this is %2) and has parts this version doesn't know: saving over it drops them")
                 .arg(Core.showTitle).arg(Core.appVersion)
    }
    function newerVersionText() {
        return qsTr("“%1” was saved with DMX Total Control %2 (this is %3): it may have parts this version doesn't know")
               .arg(Core.showTitle).arg(Core.newerShowVersion).arg(Core.appVersion)
    }
    /** (w4a) What the show open says by itself when it opens (a version
     *  open, a show of a newer version; components/opennotice.js): its bar
     *  on the setup pages; on a live page (livePage) no bar but one toast,
     *  once, when it opens there (not at each change of page), after the
     *  dialogs of the start. The red bar of newer safety settings is not
     *  one of them: on every page */
    property var openNotice: OpenNotice.create()
    /** What names it ("" nothing): the version open, the newer show */
    function openNoticeKey() {
        const parts = []
        if (Core.isVersion)
            parts.push("version:" + Core.versionFile)
        if (Core.newerShow.length > 0)
            parts.push(Core.newerShow + ":" + Core.newerShowVersion)
        return parts.join("|")
    }
    function noteOpenNotice() {
        if (OpenNotice.changed(window.openNotice, window.openNoticeKey()))
            openNoticeTimer.restart()
    }
    // (said once the show is open: what it says when it has settled, never
    // a state on its way, as a Save that drops a version and then its newer
    // show; after «Opened …», with it)
    Timer {
        id: openNoticeTimer
        interval: 0
        onTriggered: window.tellOpenNotice()
    }
    function tellOpenNotice() {
        if (!OpenNotice.take(window.openNotice, !!window.toastQueue.held, window.livePage))
            return
        // (w4fix: said once there, so read as long as a warning, in the
        // colour of an information)
        if (Core.isVersion)
            window.showMessage(window.versionText() + " · " + qsTr("its buttons («Back to this version»…) are in its bar on every page but the SHOW and Live"),
                               false, "openNotice.version", false, true)
        if (Core.newerShow === "format")
            window.showMessage(window.newerFormatText(), false, "openNotice.newer", true)
        else if (Core.newerShow === "version")
            window.showMessage(window.newerVersionText(), false, "openNotice.newer", false, true)
    }

    /* ****************************************************************
     * Parte 2 · 6: «Revisión del montaje antes del show» (Core.check)
     * ****************************************************************/
    /** Its notice when a show opens (Core.check.openNotice, 3 s after the
     *  show and the window, after the dialogs of the start): on the setup
     *  pages its bar (checkBar); on a live page (livePage: the SHOW, Live,
     *  the kiosk) no bar but one toast, once per opening (openNoticeKey),
     *  after the toasts held by those dialogs (components/opennotice.js) */
    property var checkNotice: OpenNotice.create()
    Connections {
        target: Core.check
        function onOpenNoticeChanged() {
            if (OpenNotice.changed(window.checkNotice, Core.check.openNoticeKey))
                checkNoticeTimer.restart()
        }
    }
    Timer {
        id: checkNoticeTimer
        interval: 0
        onTriggered: window.tellCheckNotice()
    }
    function tellCheckNotice() {
        if (!Core.check.openNotice || !OpenNotice.take(window.checkNotice, !!window.toastQueue.held, window.livePage))
            return
        // (grave: as long as an error; red in show mode, as its bar)
        window.showMessage(Core.check.openToast, Core.settings.showMode, "openNotice.check", !Core.settings.showMode)
    }
    // (the notice waits while the dialogs of the start are answered)
    Binding {
        target: Core.check
        property: "held"
        value: crashDialog.visible || recoveryDialog.visible || firstSteps.visible
    }

    /** The panel «Revisión del montaje» (the button «Revisar» of Patch,
     *  Outputs and Mappings, the bar). Never in the kiosk; never with the
     *  manual beside it */
    function openSetupCheck() {
        if (window.locked)
            return
        if (!setupCheckPanel.opened && !setupCheckPanel.visible) {
            setupCheckPanel.open()
            // (the devices read again, asked: never on a timer)
            Core.check.run(false)
        }
    }
    function toggleSetupCheck() {
        if (setupCheckPanel.opened || setupCheckPanel.visible)
            setupCheckPanel.close()
        else
            window.openSetupCheck()
    }
    /** To $page, then $then() (a locked page asks the password first, as goTo) */
    function goToThen(page, then) {
        const go = () => {
            window.currentPage = page
            if (then)
                Qt.callLater(then)
        }
        if (window.pageLocked(page))
            lockDialog.openUnlock(() => { Core.settings.lockedScreens = []; go() })
        else
            go()
    }
    /** $then() with the setup unlocked (its password asked first) */
    function whenSetupUnlocked(then) {
        if (window.setupLocked)
            lockDialog.openUnlock(() => { Core.settings.lockedScreens = []; then() })
        else
            then()
    }
    /** $then() with the screens $screens ("setup", "show"…) unlocked: one of
     *  them locked, the password first (it unlocks every screen) */
    function whenUnlocked(screens, then) {
        if (screens.some(s => Core.settings.lockedScreens.indexOf(s) >= 0))
            lockDialog.openUnlock(() => { Core.settings.lockedScreens = []; then() })
        else
            then()
    }
    /** Where a problem of the setup is fixed (one function for the check
     *  and the pilot of item 5), by its target (SetupProbes: SetupTarget):
     *  Outputs on its universes, the Patch on its fixtures (the list, the
     *  plan or the groups), «Altura y orientación», Mappings on its device
     *  or mapping, Scenes, Live, the editor of Fixtures, the missing files,
     *  GDTF-Share on its updates. Nothing in the kiosk (no navigation there).
     *  @return false when it has nowhere to go */
    function showProblem(problem) {
        const t = problem && problem.target ? problem.target : null
        if (!t || !t.page || window.locked)
            return false
        const ids = t.ids || []
        // (the plan moves its fixtures out from under the panel)
        const cover = setupCheckPanel.opened ? setupCheckPanel.width : 0
        switch (t.page) {
        case "outputs":
            window.showLevels = false
            window.goToThen(window.pageOutputs, () => outputsPage.reveal(t.universes || []))
            return true
        case "patch":
            window.goToThen(window.pagePatch, () => patchPage.reveal(ids, t.view || "list", cover))
            return true
        case "aim":
            window.goToThen(window.pagePatch, () => patchPage.openAim(ids))
            return true
        case "mappings":
            window.goToThen(window.pageMappings, () => {
                if ((t.device || "").length > 0)
                    mappingsPage.revealDevice(t.device)
                else if (t.mappingId >= 0)
                    mappingsPage.revealMapping(t.mappingId)
            })
            return true
        case "scenes":
            window.goToThen(window.pageScenes, () => { if (t.functionId >= 0) scenesPage.select(t.functionId) })
            return true
        case "live":
            window.goToThen(window.pageLive, null)
            return true
        case "fixtures":
            window.goToThen(window.pageFixtures, () => fixtureEditorPage.openDefinition(t.manufacturer, t.model))
            return true
        case "files":
            window.whenSetupUnlocked(() => missingFiles.open())
            return true
        case "gdtf":
            window.whenSetupUnlocked(() => window.openGdtfShare(""))
            return true
        case "options":
            // (Parte 2 · 5: the health pilot's autosave, remote control and
            // second copy, with their section in sight, flashing)
            window.goToThen(window.pageOptions, () => optionsPage.reveal(t.view || ""))
            return true
        }
        return false
    }
    /** (Parte 2 · 5) A button of the health pilot's list: where its problem
     *  is fixed. In the kiosk (held a second there) one unlock first: the
     *  locked SHOW and the locked screens together, the password once */
    function openHealthProblem(problem) {
        healthPopup.close()
        if (window.locked) {
            lockDialog.openUnlock(() => {
                Core.settings.lockedScreens = []
                window.locked = false
                window.showProblem(problem)
            })
            return
        }
        window.showProblem(problem)
    }
    /** An action of a problem of the setup ($action: SetupAction's id, with
     *  its $value). What changes the show or the patch waits for the setup
     *  to be unlocked */
    function runProblemAction(problem, action, value) {
        switch (action) {
        case "show":
            window.showProblem(problem)
            break
        case "useAddress":
            window.whenSetupUnlocked(() => {
                const input = Core.dmxInputs.useNetworkAddress(value.from, value.to)
                const moved = Core.io.useNetworkAddress(value.from, value.to)
                if (moved > 0)
                    window.showMessage(qsTr("%n output(s) now go out by %1", "", moved).arg(value.to))
                else if (input)
                    window.showMessage(qsTr("The DMX input now comes in by %1").arg(value.to))
                else
                    window.showMessage(qsTr("No output goes out by %1 any more").arg(value.from), true)
            })
            break
        case "enable":
            window.whenSetupUnlocked(() => Core.mapping.setDeviceEnabled(value, true))
            break
        case "ledsOff":
            // (w6fix: the LEDs of a controller that fell back to another
            // device's output; the show keeps the one it asked for)
            window.whenSetupUnlocked(() => Core.mapping.setDeviceFeedback(value, false))
            break
        case "showFixtures":
            window.whenSetupUnlocked(() => window.showShowFixtures())
            break
        case "searchGdtf": {
            // (the maker and the model, without the « (GDTF)» an import adds)
            const text = ((value.manufacturer || "") + " " + (value.model || "")).replace(/ \(GDTF\)$/, "").trim()
            window.whenSetupUnlocked(() => window.openGdtfShare(text))
            break
        }
        case "growStage":
            window.whenSetupUnlocked(() => {
                if (!Core.check.growStageToFixtures())
                    window.showMessage(Core.check.lastError, true)
            })
            break
        case "checkGdtf":
            // (asked by a click: a new list from GDTF-Share, signing in in its
            // window if needed; nothing of the show is sent)
            window.whenSetupUnlocked(() => {
                window.openGdtfShare("")
                Core.check.checkGdtfNow()
            })
            break
        case "importTable":
            window.goToThen(window.pagePatch, () => patchPage.importTableAgain())
            break
        }
    }
    /** GDTF-Share's window for the check: on $text, or on its updates ("") */
    function openGdtfShare(text) {
        checkShareLoader.active = true
        const dialog = checkShareLoader.item
        if (!dialog)
            return
        if (text.length > 0)
            dialog.openSearch(text)
        else
            dialog.openUpdates()
    }

    Connections {
        target: Core
        function onVersionChanged() { window.noteOpenNotice() }
        function onNewerShowChanged() {
            if (Core.newerShow === "") {
                window.newerVersionHidden = false
                window.newerFormatHidden = false
            }
            // (w4fix: another show, or one with its own newer safety
            // settings: the red bar held for the one before goes)
            if (!Core.newerShowSafety || !Core.newerShowSafetyAcknowledged)
                window.newerSafetyBarHeld = false
            window.noteOpenNotice()
        }
        // the note of a Save (Parte 2 · 3a): its previous version couldn't be
        // kept (warning, once per show and error; w3fix: in its colour, and
        // red when it was kept on purpose: a restore, «Save over it»), or
        // where the first one is. In the place of «Show saved»
        function onSaveNotice(text, level) {
            window.showMessage(text, level === "error", "save", level === "warning")
        }
    }
    // Parte 2 · 3b: what the copy in the second folder says (the folder
    // missing at a Save, once per show: w6fix, under «Show saved», never in
    // the place of the note of the versions; a failure, red, once per error;
    // «Copia hecha en …»; the copies another computer changed, kept aside:
    // one message per copy). Its key says which replaces which
    Connections {
        target: Core.backup
        function onNotice(text, level, key) {
            window.showMessage(text, level === "error", key, level === "warning")
        }
    }
    /** Developer option --versions: the ▾ of Open, on «Previous versions»
     *  (the submenu opens on a click, as offscreen) */
    function openVersionsMenu() {
        Core.versions.refresh()
        recentMenu.popupBelow(recentButton)
        Qt.callLater(() => {
            for (let i = 0; i < recentMenu.count; i++) {
                const item = recentMenu.itemAt(i)
                if (item && item.subMenu === versionsMenu) {
                    item.triggered()
                    break
                }
            }
        })
    }

    /** A QLC+ show with cue lists and no cuelists: where they become cuelists */
    function qlcCueListsHint() {
        if (Core.qlcCueListCount === 0 || Core.functions.some(f => f.type === "Cuelist"))
            return ""
        return " · " + qsTr("%n QLC+ cue list(s): Scenes › New › QLC+ cue lists…", "", Core.qlcCueListCount)
    }

    /** Do $action (New, Open...: it replaces the show) once the unsaved
     *  changes are saved or left, as the user says. In show mode a button
     *  is held first, also without changes ($kind: "new", "open" or "close",
     *  what the question says; "open" when it is left out) */
    function whenSaved(action, kind) {
        const proceed = () => {
            if (Core.modified) {
                closeDialog.then = action
                closeDialog.open()
            } else {
                action()
            }
        }
        if (Core.settings.showMode)
            askHold(kind || "open", proceed)
        else
            proceed()
    }
    /** Show mode: hold a button before what ends the show ($kind as whenSaved) */
    function askHold(kind, then) {
        if (kind === "close")
            holdDialog.ask(qsTr("Close DMX Total Control?"), "", qsTr("Hold to close"), then)
        else if (kind === "new")
            holdDialog.ask(qsTr("Start a new show?"), "", qsTr("Hold to continue"), then)
        else
            holdDialog.ask(qsTr("Open another show?"), "", qsTr("Hold to open"), then)
    }

    /** A second launch of the program (a show opened from the Explorer)
     *  came here: the show opens as File > Open opens it. Not while the
     *  SHOW or the setup is locked: it only says so */
    function openFromOutside(url) {
        if (window.locked || window.setupLocked)
            showMessage(qsTr("The screens are locked: another show can't be opened now"), true)
        else
            whenSaved(() => window.openShow(url), "open")
    }

    /** The battery, outside show mode (in show mode a banner says it until
     *  the charger is plugged in): a message once each time it runs on it,
     *  and once more when it is low. Options says it too */
    property bool toldOnBattery: false
    property bool toldLowBattery: false
    function tellPower() {
        if (!Core.power.onBattery) {
            toldOnBattery = false
            toldLowBattery = false
            return
        }
        if (Core.settings.showMode || (toldOnBattery && (toldLowBattery || !Core.power.batteryLow)))
            return
        toldOnBattery = true
        toldLowBattery = Core.power.batteryLow
        showMessage(batteryText(), true)
    }
    function batteryText() {
        return qsTr("Running on battery: plug in the charger")
               + (Core.power.batteryLow ? "  ·  " + qsTr("Battery at %1 %").arg(Core.power.batteryPercent) : "")
    }
    Connections {
        target: Core.power
        function onChanged() { window.tellPower() }
    }

    /** The example shows installed with the program */
    readonly property var exampleShows: Core.examples()

    // the page of the manual about the page on screen (its row of pageTable)
    function helpPage() {
        const p = pageEntry(window.locked ? window.pageShow : window.currentPage)
        return p ? p.manual : "index"
    }
    function showHelp() {
        if (helpPanel.opened)
            helpPanel.close()
        else
            helpPanel.show(helpPage())
    }

    // the downloaded update: the show saved (or not) first, then the installer
    // runs and opens the program again
    function installUpdate() {
        whenSaved(() => {
            if (Core.updates.installNow()) {
                window.closeConfirmed = true
                window.close()
            } else {
                showMessage(Core.updates.error, true)
            }
        }, "close")
    }

    property int beforeFullScreen: Window.Windowed
    function setFullScreen(enable) {
        if (enable && window.visibility !== Window.FullScreen)
            beforeFullScreen = window.visibility === Window.Maximized ? Window.Maximized : Window.Windowed
        window.visibility = enable ? Window.FullScreen : beforeFullScreen
    }
    /** How it shows, or showed before it was minimized */
    property int shownAs: Window.Windowed
    onVisibilityChanged: if (visibility !== Window.Minimized && visibility !== Window.Hidden) shownAs = visibility
    /** The place $was is on the screen $s (its title bar can be taken) */
    function placeOn(was, s) {
        const middle = was.x + was.width / 2, top = was.y + 20
        return middle >= s.virtualX && middle < s.virtualX + s.width && top >= s.virtualY && top < s.virtualY + s.height
    }
    /** The window where it was the last time (on a screen that isn't there
     *  any more: where Windows puts it) */
    function comeBack() {
        const was = Core.settings.mainWindow
        if (was.width > 0 && was.height > 0) {
            width = was.width
            height = was.height
            if (Application.screens.some(s => placeOn(was, s))) {
                x = was.x
                y = was.y
            }
        }
        if (was.maximized)
            visibility = Window.Maximized
    }
    function keepPlace() {
        const how = shownAs === Window.FullScreen ? beforeFullScreen : shownAs
        const kept = Object.assign({}, Core.settings.mainWindow, { maximized: how === Window.Maximized })
        if (visibility === Window.Windowed)
            Object.assign(kept, { x: x, y: y, width: width, height: height })
        // (full size on another screen than that place: it comes back to it)
        else if (visibility !== Window.Minimized && !placeOn(kept, screen))
            Object.assign(kept, { x: screen.virtualX + 40, y: screen.virtualY + 40,
                                  width: Math.min(kept.width || 1440, screen.width - 80), height: Math.min(kept.height || 900, screen.height - 80) })
        Core.settings.mainWindow = kept
    }

    // the show given to open (or the last one) couldn't be opened, or it
    // opened without some of its files: said once, false when all went well
    function tellOpenProblems() {
        if (Core.lastError.length > 0)
            showMessage(Core.lastError, true)
        else if (Core.missingFiles.length > 0)
            missingFiles.notify()
        else
            return false
        return true
    }

    onClosing: (close) => {
        // show mode: a held button first, also without changes (the window's
        // ×, Alt+F4, the menu of the taskbar); then the changes, as always.
        // (the hold counts for this close only: a cancelled question of the
        // changes asks for it again)
        const held = holdPassed
        holdPassed = false
        if (Core.settings.showMode && !held && !closeConfirmed) {
            close.accepted = false
            askHold("close", () => { window.holdPassed = true; window.close() })
            return
        }
        if (Core.modified && !closeConfirmed) {
            close.accepted = false
            closeDialog.then = null
            closeDialog.open()
            return
        }
        secondWindow.leave()
        keepPlace()
    }

    Component.onCompleted: {
        comeBack()
        // the SHOW full screen at startup, locked as a kiosk if asked
        if (Core.settings.startShowFullScreen) {
            currentPage = pageShow
            setFullScreen(true)
            if (Core.settings.startShowLocked)
                locked = true
        }
        // (barra de pestañas · ola 1) «Página al arrancar»: never after a
        // session that didn't end cleanly («Volver a lo que sonaba», Ctrl+Z,
        // on Live), never a page that asks the password (no dialog at
        // start). --page comes after this (main.cpp) and wins
        else if (Core.startup.kind === "none" && Core.startup.safeStart === 0) {
            currentPage = startPageOf(Core.settings.startPage, Core.settings.lastPage)
        }
        // («La última que usé»: the page this session starts on, also Live
        // after an unexpected close; no change of page says it)
        rememberPage()
        // the second window, as it was when the program closed
        const other = Core.settings.secondWindow
        if (other.open === true && Core.startup.safeStart === 0) {
            secondWindow.openOn(other.view || "", other.page || "", true)
            // (a new window takes the keyboard)
            Qt.callLater(window.requestActivate)
        }
        // on the battery from the start (the problems of the show say more)
        tellPower()
        // (the problems of the show opened wait for the answer: the copy may
        // replace it). After a session that didn't end cleanly, the dialog of
        // that start first (Parte 2 · 2: crashDialog tells the problems once
        // it is answered), or its banner
        const crashAsked = crashDialog.begin()
        // (w2fix: the toasts of the show opened, its parks, its protected
        // effects, wait for the answer: not under the dialog, unread)
        if (crashAsked)
            window.holdToasts()
        if (!crashAsked && Core.hasRecovery) {
            recoveryDialog.open()
            window.holdToasts()
        }
        // the very first start: the first steps guide, once (never after a
        // start that had something to say)
        else if (!crashAsked && !tellOpenProblems() && !Core.settings.guideShown && !Core.settings.startShowFullScreen
                 && Core.settings.recentShows.length === 0 && Core.startup.kind === "none" && Core.startup.safeStart === 0)
            firstSteps.start()
        Core.settings.guideShown = true
        // (w4a: the show opened before the window, a version or of a newer
        // version: on a live page its toast, after those dialogs)
        noteOpenNotice()
        // (Parte 2 · 5: what the health pilot says already doesn't flash)
        pilotSerial = Core.health.serial
    }

    /* ****************************************************************
     * Keyboard shortcuts
     * ****************************************************************/
    Shortcut { sequences: [StandardKey.Save]; enabled: !window.locked; onActivated: window.saveOrAsk() }
    Shortcut { sequences: [StandardKey.SaveAs]; enabled: !window.locked && !window.setupLocked; onActivated: window.saveAs() }
    Shortcut { sequences: [StandardKey.Open]; enabled: !window.locked && !window.setupLocked; onActivated: window.whenSaved(() => openDialog.start(), "open") }
    Shortcut { sequences: [StandardKey.New]; enabled: !window.locked && !window.setupLocked; onActivated: window.whenSaved(() => Core.newShow(), "new") }
    Shortcut { sequence: "F1"; enabled: !window.locked; onActivated: window.currentPage = window.pageLive }
    Shortcut { sequence: "F2"; enabled: !window.locked; onActivated: window.openShowTab() }
    Shortcut { sequence: "F3"; enabled: !window.locked; onActivated: window.goTo(window.pageProgram) }
    Shortcut { sequence: "F4"; enabled: !window.locked; onActivated: window.goTo(window.pageScenes) }
    Shortcut { sequence: "F5"; enabled: !window.locked; onActivated: window.goTo(window.pagePatch) }
    Shortcut { sequence: "F6"; enabled: !window.locked; onActivated: window.goTo(window.pageFixtures) }
    Shortcut { sequence: "F7"; enabled: !window.locked; onActivated: window.goTo(window.pageOutputs) }
    Shortcut { sequence: "F8"; enabled: !window.locked; onActivated: window.goTo(window.pageMappings) }
    Shortcut { sequence: "F9"; enabled: !window.locked; onActivated: window.goTo(window.pageOptions) }
    Shortcut { sequence: "F10"; enabled: !window.locked; onActivated: window.goTo(window.pagePlaybacks) }
    // (barra de pestañas · ola 1) Ctrl+1…Ctrl+9 (also on the keypad): the
    // tab 1…9 of the rail of this computer, as a click on it (a locked page
    // asks the password). F1-F10 stay on their pages wherever their tabs are
    Shortcut { sequences: ["Ctrl+1", "Ctrl+Num+1"]; enabled: !window.locked; onActivated: window.goToTab(0) }
    Shortcut { sequences: ["Ctrl+2", "Ctrl+Num+2"]; enabled: !window.locked; onActivated: window.goToTab(1) }
    Shortcut { sequences: ["Ctrl+3", "Ctrl+Num+3"]; enabled: !window.locked; onActivated: window.goToTab(2) }
    Shortcut { sequences: ["Ctrl+4", "Ctrl+Num+4"]; enabled: !window.locked; onActivated: window.goToTab(3) }
    Shortcut { sequences: ["Ctrl+5", "Ctrl+Num+5"]; enabled: !window.locked; onActivated: window.goToTab(4) }
    Shortcut { sequences: ["Ctrl+6", "Ctrl+Num+6"]; enabled: !window.locked; onActivated: window.goToTab(5) }
    Shortcut { sequences: ["Ctrl+7", "Ctrl+Num+7"]; enabled: !window.locked; onActivated: window.goToTab(6) }
    Shortcut { sequences: ["Ctrl+8", "Ctrl+Num+8"]; enabled: !window.locked; onActivated: window.goToTab(7) }
    Shortcut { sequences: ["Ctrl+9", "Ctrl+Num+9"]; enabled: !window.locked; onActivated: window.goToTab(8) }
    // the Playbacks page: Space is Main GO, Shift+Space Main Back, PgUp/PgDown the pages
    // (not while typing in a text field). GO and Back fire once per press, as
    // a console key: a held Space doesn't run through the cues
    readonly property bool textFocus: activeFocusItem !== null && activeFocusItem.cursorPosition !== undefined
    // A hidden page keeps the focus of its fields: after Program (its command
    // line takes the focus), what was typed on the next page went into the
    // hidden command line and the keyboard mappings stopped. The window takes
    // it back, unless the page shown took it (Show, Playbacks, Program)
    function dropHiddenFocus() {
        if (activeFocusItem !== null && !activeFocusItem.visible)
            contentItem.forceActiveFocus()
    }
    readonly property bool playbackKeys: !window.locked && window.currentPage === window.pagePlaybacks && !window.textFocus
    // what Stop all (or Release groups) stopped plays again, for some
    // seconds: Ctrl+Z in Live and in the SHOW (not while it is edited: there
    // Ctrl+Z undoes an edit), never while typing
    readonly property int shownPage: window.locked ? window.pageShow : window.currentPage
    /** (Parte 2, w4a) The live pages: the SHOW, Live and the kiosk (the
     *  locked SHOW). There a bar that comes moves the buttons under the
     *  operator's hand: what a show says when it opens is a toast there, and
     *  its bar is only on the setup pages (every other page, Playbacks too).
     *  The one test of it: item 6's notice at open (the check of the setup)
     *  and item 4's offer of a new MIDI controller must use it too. Part 1's
     *  danger bars and the red bar of newer safety settings are on every page */
    readonly property bool livePage: window.locked || window.shownPage === window.pageShow
                                     || window.shownPage === window.pageLive
    // (Parte 2 · 6, w6fix: the panel of the check closes there, the kiosk
    // too: over the SHOW or Live it would cover the buttons under the
    // operator's hand, the reason its notice is a toast there. «Revisar»
    // opens it again on a setup page)
    onLivePageChanged: if (livePage) setupCheckPanel.close()
    /** Ctrl+Z brings it back on the page shown (the bar says it only then) */
    readonly property bool recallKey: !window.textFocus &&
        (window.shownPage === window.pageLive || (window.shownPage === window.pageShow && !showPage.editing))
    // (and, after an unexpected close, what played then: once its dialog is
    // answered, from the bar «Antes del cierre»; what Stop all stopped first)
    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: (Core.recall.available || (Core.liveResume.offered && !crashDialog.visible)) && window.recallKey
        // (w2fix: what Stop all stopped first; then the bar's offer, its
        // first 500 ms no answer, the changes of the show open asked first)
        onActivated: {
            if (Core.recall.available)
                Core.liveResume.recallOrResume()
            else if (Date.now() - window.resumeBarShownAt >= 500)
                window.resumeBack()
        }
    }
    Shortcut { sequence: "Space"; enabled: window.playbackKeys; autoRepeat: false; onActivated: Core.playbacks.mainGo() }
    Shortcut { sequence: "Shift+Space"; enabled: window.playbackKeys; autoRepeat: false; onActivated: Core.playbacks.mainBack() }
    Shortcut { sequence: "PgUp"; enabled: window.playbackKeys; onActivated: Core.playbacks.previousPage() }
    Shortcut { sequence: "PgDown"; enabled: window.playbackKeys; onActivated: Core.playbacks.nextPage() }
    Shortcut { sequence: "F11"; onActivated: window.setFullScreen(window.visibility !== Window.FullScreen) }
    // the manual of the page on screen (F1-F10 open the pages)
    Shortcut { sequence: "F12"; onActivated: window.showHelp() }
    Shortcut { sequence: "Ctrl+B"; onActivated: Core.blackout = !Core.blackout }
    // on the Show page the letters belong to the buttons of the technician
    Shortcut { sequence: "G"; enabled: window.currentPage !== window.pageShow; onActivated: Core.drive.beatGo() }
    Shortcut { sequence: "Ctrl+Right"; onActivated: Core.zones.nextAll() }
    Shortcut { sequence: "Ctrl+Left"; onActivated: Core.zones.previousAll() }
    // while learning a mapping, Esc only cancels it; a menu, a list or a
    // dialog open, it closes it; Record armed, it disarms it; groups isolated
    // on the plan of the Patch or of «Programar», it ends that (the next Esc
    // stops all). While Stop all fades, Esc always stops at once (as its
    // button says)
    readonly property bool isolationOnPage: !Core.stopFading
                                            && ((window.currentPage === window.pagePatch && patchPage.isolatedGroupIds.length > 0)
                                                || (window.programShown && Core.programmer.isolatedGroups.length > 0))
                                            && !secondWindow.active
    Shortcut {
        sequence: "Esc"
        context: Qt.ApplicationShortcut
        onActivated: {
            // (from the second window, nothing of this one is in its way: only
            // what is being learnt, and Record of its own playbacks)
            const here = !secondWindow.active
            // (the question of the show mode first: Esc only cancels it, nothing stops)
            if (here && holdDialog.opened) holdDialog.close()
            else if (Core.mapping.pendingTarget.target !== undefined) Core.mapping.cancelLearn()
            else if (Core.mapping.learnMode) Core.mapping.learnMode = false
            // (a dialog, a menu or a list open closes; a field being written
            // goes back to what it said)
            else if (!Core.stopFading && Core.mapping.takeEsc(here ? window : secondWindow)) return
            else if (!here && secondWindow.takeEsc()) return
            else if (here && playbacksPage.recordArmed) playbacksPage.recordArmed = false
            else if (here && !Core.stopFading && window.currentPage === window.pageShow && showPage.takeEsc()) return
            else if (window.isolationOnPage && window.currentPage === window.pagePatch) patchPage.endIsolation()
            else if (window.isolationOnPage && window.programShown) Core.programmer.endIsolation()
            else {
                // (Parte 2 · 5: the list of the health pilot, opened when
                // something is wrong, never takes Esc: it stops all and the
                // list closes, in the same press)
                healthPopup.close()
                Core.stopAll()
            }
        }
    }
    // (Parte 2 · 5) The health pilot: a red toast when a problem becomes an
    // error, «Resuelto: …» when it ends (never for warnings, nor for what
    // the sources tell themselves, nor for what was missing when the show
    // opened: Core.health only signals the ones to tell). It flashes three
    // times on a new problem or a level up
    Connections {
        target: Core.health
        function onProblemRaised(text, detail, key) {
            window.showMessage(detail.length > 0 ? text + " · " + detail : text, true, "health:" + key)
        }
        function onProblemResolved(text, key) {
            window.showMessage(qsTr("Resolved: %1").arg(text), false, "health:" + key)
        }
        function onChanged() {
            if (window.pilotSerial >= 0 && Core.health.serial > window.pilotSerial && Core.health.level !== "ok")
                pilotFlashRun.restart()
            window.pilotSerial = Core.health.serial
        }
    }
    Connections {
        target: Core.mapping
        function onLearnt(description) { window.showMessage(qsTr("Mapped: %1").arg(description)) }
        // (barra de pestañas · ola 2) «Ir a una pestaña»: a pad, a key
        function onPageWanted(id) { window.padGoTo(id) }
        // (ola 3) «Página del SHOW»
        function onShowPageWanted(id) { window.padShowPage(id) }
        // (a show opened with mappings on the Pause key, the show stop's now:
        // an error; Parte 2 · 4: the controllers a show opened without, the
        // mappings moved to another device, «Devices searched again»: not)
        function onMessage(text, isError) { window.showMessage(text, isError) }
        // Parte 2 · 4: a controller unplugged (red, with what it held let go
        // of), back, back under another name, there and not opening (red):
        // one message per device at a time
        function onControllerChanged(name, state, released, key, text) {
            window.tellController(key, text, state === "gone" || state === "busy")
        }
        // (D3) a MIDI controller plugged in that the show may want: offered
        function onNewController(key, name) { window.offerController(key, name) }
        // (its bar goes once it is enabled, or unplugged again)
        function onDevicesChanged() {
            if (window.newControllerKey.length === 0)
                return
            const device = Core.mapping.devices.find(d => d.key === window.newControllerKey)
            if (!device || device.enabled)
                window.dropControllerOffer()
        }
    }
    /* ****************************************************************
     * Parte 2 · 4: «Los controladores MIDI se reconectan solos»
     * ****************************************************************/
    /** What each controller said last (components/devicetoasts.js): a flaky
     *  cable says at most one thing per device every 5 s, the last state
     *  winning; while its message is on screen, the new one takes its place */
    property var deviceToasts: DeviceToasts.create()
    function tellController(key, text, isError) {
        const toastKey = "controller:" + key
        const now = Date.now()
        const message = DeviceToasts.add(window.deviceToasts, key, text, isError, now,
                                         ToastQueue.has(window.toastQueue, toastKey))
        if (message)
            window.showMessage(message.text, message.error, toastKey)
        window.scheduleControllerToasts()
    }
    function scheduleControllerToasts() {
        const wait = DeviceToasts.nextCheck(window.deviceToasts, Date.now())
        if (wait < 0) {
            controllerToastTimer.stop()
        } else {
            controllerToastTimer.interval = Math.max(1, wait)
            controllerToastTimer.restart()
        }
    }
    Timer {
        id: controllerToastTimer
        onTriggered: {
            for (const message of DeviceToasts.due(window.deviceToasts, Date.now()))
                window.showMessage(message.text, message.error, "controller:" + message.key)
            window.scheduleControllerToasts()
        }
    }
    /** (D3) A MIDI controller plugged in that the show doesn't use and may
     *  want (a known controller, or one its mappings name): offered, one at
     *  a time (the latest), until «Enable», ×, or the device enabled
     *  (Mappings) or unplugged again. As the bars of a show that opens, its
     *  bar is only on the setup pages: on a live page (livePage: the SHOW,
     *  Live, the kiosk) it would move the buttons under the operator's hand,
     *  so there one toast says it when it is offered (not again at a change
     *  of page, nor for one its bar already showed; after the dialogs of the
     *  start: components/opennotice.js), and its bar waits on the setup
     *  pages */
    property string newControllerKey: ""
    property string newControllerName: ""
    /** When its bar came (also with a change of page, or another controller
     *  offered in its place): «Enable» and its × take no click for 500 ms
     *  (the hand was on what was there) */
    property double newControllerShownAt: 0
    /** ... nor for 500 ms after the bar of the check came right above it (by
     *  itself, 3 s after a show: it pushes this one down, under the hand),
     *  nor after the other bars (barsGuarded) */
    function controllerBarGuarded() {
        return window.checkBarGuarded() || Date.now() - window.newControllerShownAt < 500
    }
    property var controllerOfferNotice: OpenNotice.create()
    function offerController(key, name) {
        window.newControllerKey = key
        window.newControllerName = name
        window.newControllerShownAt = Date.now()
        if (OpenNotice.changed(window.controllerOfferNotice, key))
            window.tellControllerOffer()
    }
    function dropControllerOffer() {
        window.newControllerKey = ""
        window.newControllerName = ""
        // (the same one plugged in again is offered again)
        OpenNotice.changed(window.controllerOfferNotice, "")
        // (its toast still waiting its turn behind another says it no more:
        // nothing to enable there; the one on screen stays its time)
        if (ToastQueue.remove(window.toastQueue, "newController"))
            window.updateToast()
    }
    function tellControllerOffer() {
        if (!OpenNotice.take(window.controllerOfferNotice, !!window.toastQueue.held, window.livePage))
            return
        // (one key for all of them: a flaky cable or several controllers
        // never stack toasts, the last one wins)
        window.showMessage(qsTr("New MIDI controller: %1 · enable it in Mappings › Devices").arg(window.newControllerName),
                           false, "newController")
    }
    // nothing protects the show when the autosave fails (a full disk, a
    // read-only file): the user must know
    Connections {
        target: Core
        function onAutosaveFailed(error) { window.showMessage(qsTr("Autosave failed: %1").arg(error), true) }
    }
    // a show opened with fixtures whose definitions are missing (Parte 2 · 1).
    // (Parte 2 · 6: with «Check the setup when a show opens» on, its notice
    // says it, the stand-ins first, and «Check» lists them: this toast only
    // with it off, or with the SHOW locked. w6fix: only for stand-ins of
    // several channels ($error: they only go dark), the grave ones the
    // notice carries; those of one channel are a warning, never in it: their
    // own toast says them)
    Connections {
        target: Core.showFixtures
        function onMessage(text, error, key) {
            if (key === "fixtures.standIn" && error && Core.settings.checkOnOpen && !window.locked)
                return
            window.showMessage(text, error, key)
        }
    }
    // what the playbacks and the cuelist editor have to say, from any page
    Connections {
        target: Core.playbacks
        function onMessage(text, error) { window.showMessage(text, error) }
    }
    Connections {
        target: Core.cuelists
        function onMessage(text) { window.showMessage(text, true) }
    }
    // the protected special effects: a fixture protected by itself (its new
    // name or icon), an arming refused, a log that can't be written
    Connections {
        target: Core.patch
        function onProtectionMessage(text) { window.showMessage(text) }
    }
    // (a change of the patch that can't be undone any more, or not all of it)
    Connections {
        target: Core.patchHistory
        function onMessage(text) { window.showMessage(text) }
    }
    // (protected special effects left out of an FX of the programmer)
    Connections {
        target: Core.programmer
        function onMessage(text) { window.showMessage(text) }
    }
    // (what Stop all stopped, brought back)
    Connections {
        target: Core.recall
        function onMessage(text) { window.showMessage(text) }
        function onTaken() { window.restartRecall() }
    }
    // (what played before an unexpected close, brought back: Parte 2 · 2)
    Connections {
        target: Core.liveResume
        function onMessage(text, error) { window.showMessage(text, error) }
    }
    /** When the bar «Antes del cierre» came (a click right after does nothing) */
    property double resumeBarShownAt: 0
    /** (w2fix) «Volver a lo que sonaba» from the window (the bar, Ctrl+Z):
     *  when it replaces the show open, which has changes, «¿Guardar
     *  cambios?» first */
    function resumeBack() {
        if (Core.modified && Core.liveResume.replacesOpenShow())
            whenSaved(() => Core.liveResume.resume(true), "open")
        else
            Core.liveResume.resume()
    }
    /** (w2fix) The bar keeps its place a moment once the offer ended (a tap
     *  on the SHOW, in Directo, in the kiosk): the buttons under the hand
     *  don't jump with the tap that ended it. Its text then */
    property bool resumeBarHeld: false
    property string resumeBarHeldText: ""
    Timer {
        id: resumeBarRelease
        interval: 4000
        onTriggered: window.resumeBarHeld = false
    }
    /** (w4fix) The red bar of newer safety settings keeps its place a
     *  moment after «Understood», «Understood» hidden (on every page): what
     *  is under it (the SHOW's «Lock», Live's «New group», the × and «Save
     *  as…» of the bar of a newer show, «Back» of «Antes del cierre») never
     *  takes the second tap of a quick double tap */
    property bool newerSafetyBarHeld: false
    Timer {
        id: newerSafetyBarRelease
        interval: 1500
        onTriggered: window.newerSafetyBarHeld = false
    }
    onShownPageChanged: {
        resumeBarHeld = false
        newerSafetyBarHeld = false
    }
    Connections {
        target: Core.liveResume
        function onEnded(reason) {
            // (the × of the bar, the dialog: nothing to keep)
            if (reason === "declined" || crashDialog.visible || window.resumeBarShownAt <= 0)
                return
            if (!window.livePage)
                return
            window.resumeBarHeldText = reason === "used" ? qsTr("Back to what was playing")
                                                         : qsTr("What was playing before the close is no longer offered")
            window.resumeBarHeld = true
            resumeBarRelease.restart()
        }
    }
    /** The developer option --crash-ui: a step of the start after a crash */
    function crashStep(step) {
        if (step === "copies" || step === "copy") {
            // (the copy of the dialog kept aside, as an answer without it does)
            crashDialog.close()
            window.releaseToasts()
            Core.keepRecoveryAside()
            Core.startup.refreshAsideCopies()
            if (step === "copy" && Core.startup.asideCopies.length > 0)
                recoveryCopyDialog.ask(Core.startup.asideCopies[0])
            else
                recentMenu.popupBelow(recentButton)
        } else if (step === "options") {
            currentPage = pageOptions
        } else {
            crashDialog.devStep(step)
        }
    }
    /** What is left of the time to bring back what Stop all stopped, 1 to 0
     *  (the strip of its bar) */
    property real recallLeft: 1
    NumberAnimation on recallLeft {
        id: recallCountdown
        running: false
        to: 0
    }
    /** Its bar hidden (×) until the next Stop all */
    property bool recallHidden: false
    /** When its bar came (again): a tap on «Bring back» right after a Stop
     *  all (a second panic tap) does nothing */
    property double recallShownAt: 0
    function restartRecall() {
        recallHidden = false
        recallShownAt = Date.now()
        recallCountdown.stop()
        const total = Math.max(1, Core.recall.windowMs)
        const left = Math.max(0, Math.min(total, Core.recall.msLeft()))
        recallCountdown.from = left / total
        recallCountdown.duration = left
        recallCountdown.start()
    }
    Connections {
        target: Core.safety
        function onMessage(text, error) { window.showMessage(text, error) }
        // (by hand, Stop all, Blackout, another show, some minutes without a fire)
        function onDisarmed(reason) {
            window.showMessage(qsTr("Special effects disarmed: %1").arg(Core.safety.reasonText(reason)))
        }
    }
    /** How far a hold of the show stop is, 0 to 1 (it runs while one holds it) */
    property real holdProgress: 0
    NumberAnimation on holdProgress {
        running: Core.safety.holding
        from: 0; to: 1
        duration: Core.safety.holdMs
    }
    // (and the super scene editor: an audio it can't add, static values)
    Connections {
        target: Core.timeline
        function onMessage(text) { window.showMessage(text, true) }
    }
    // Alt+click on a control puts it on the SHOW
    Connections {
        target: Core.surface
        function onControlAdded(where) { window.showMessage(qsTr("Added to the SHOW, page “%1”").arg(where.pageName)) }
    }
    // the check of the start found new fixtures in the Open Fixture Library
    Connections {
        target: Core.library
        function onOflUpdateFound() { window.showMessage(qsTr("New fixtures in the Open Fixture Library: update it in Options")) }
    }
    // and newer revisions on GDTF-Share of the fixtures downloaded from it
    Connections {
        target: Core.library.share
        function onUpdatesFound(count) {
            window.showMessage(qsTr("%n fixture(s) have a newer revision on GDTF-Share: update them in Options", "", count))
        }
    }
    // «Visualizador 3D»: what the link says (connected, closed, a show it
    // could not open)
    Connections {
        target: Core.visualizer
        function onNotice(text, isError) { window.showMessage(text, isError) }
    }
    // (installed or removed while this program was in the background: the
    // cube of the top bar follows)
    Connections {
        target: Qt.application
        function onStateChanged() {
            if (Qt.application.state === Qt.ApplicationActive)
                Core.visualizer.refreshProgram()
        }
    }

    AppFileDialog {
        id: openDialog
        title: qsTr("Open show")
        nameFilters: [qsTr("Show files (*.qxw)"), qsTr("All files (*)")]
        onAccepted: window.openShow(selectedFile)
    }

    AppFileDialog {
        id: saveDialog
        property var then: null
        title: qsTr("Save show as")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "qxw"
        nameFilters: [qsTr("Show files (*.qxw)")]
        /** (Parte 2 · 3a) It was opened on a name proposed (saveAs) */
        property bool proposing: false
        onAccepted: {
            // (over a show of a newer version it may ask first: runSave)
            const url = selectedFile
            const after = then
            then = null
            window.runSave(() => Core.saveShow(url), after)
        }
        onRejected: then = null
    }

    /* ****************************************************************
     * Top bar
     * ****************************************************************/
    header: Rectangle {
        height: 56
        color: Theme.surface

        Rectangle {
            height: 1
            color: Theme.border
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        }

        // (Parte 2 · 5) the health pilot behind the logo and the title: an
        // amber tint with its edge for a warning, the red of the danger
        // banners for an error, nothing while all is well
        Rectangle {
            id: pilotBack
            x: barRow.x + pilotLogo.x - 6
            y: (parent.height - height) / 2
            width: titleColumn.x + titleColumn.width - pilotLogo.x + 12
            height: 46
            radius: Theme.radiusSmall
            visible: window.healthLevel !== "ok"
            color: window.pilotFill
            border.width: window.healthLevel === "warning" ? 1 : 0
            border.color: Theme.warning
            opacity: window.pilotFlash
        }

        RowLayout {
            id: barRow
            anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
            // (a narrow window: closer, so Stop all stays in sight)
            spacing: window.tightBar ? 4 : window.narrowBar ? 6 : 10

            // brand: the icon of the application, with the health pilot on
            // its corner (Parte 2 · 5): a green dot while all is well, amber
            // for a warning, a warning sign on red for an error
            Item {
                id: pilotLogo
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                opacity: window.pilotFlash
                Image {
                    anchors.fill: parent
                    source: "qrc:/icons/dtc-64.png"
                    sourceSize: Qt.size(64, 64)
                    smooth: true
                    mipmap: true
                    // (dimmed at night, as the colours of the lights; the
                    // dot and the sign of the pilot are not)
                    opacity: Theme.lightLevel
                }
                Rectangle {
                    visible: window.healthLevel !== "error"
                    anchors { right: parent.right; bottom: parent.bottom; rightMargin: -3; bottomMargin: -3 }
                    width: 12
                    height: 12
                    radius: 6
                    color: window.healthLevel === "warning" ? Theme.warning : Theme.success
                    border.width: 2
                    border.color: Theme.surface
                }
                Rectangle {
                    visible: window.healthLevel === "error"
                    anchors { right: parent.right; bottom: parent.bottom; rightMargin: -4; bottomMargin: -4 }
                    width: 16
                    height: 16
                    radius: 8
                    color: Theme.fill(Theme.danger)
                    border.width: 1
                    border.color: window.pilotText
                    IconLabel {
                        anchors.centerIn: parent
                        anchors.verticalCenterOffset: -1
                        icon: Theme.iconWarning
                        size: 8
                        color: window.pilotText
                    }
                }
            }
            // the show title gives way first when the bar is short. (Parte 2
            // · 5) Its first line is the health pilot's: the name of the
            // program while all is well, else what is wrong (the newest of
            // the worst; «+N» the others, never shortened). Its width is never
            // the pilot's text (titleRoom): the file buttons never move; with
            // the SHOW locked it takes their room too
            ColumnLayout {
                id: titleColumn
                Layout.rightMargin: 12
                Layout.fillWidth: true
                Layout.minimumWidth: 90
                Layout.preferredWidth: window.titleRoom
                Layout.maximumWidth: window.titleRoom
                spacing: 0
                Item {
                    Layout.fillWidth: true
                    implicitHeight: appNameText.implicitHeight
                    Text {
                        id: appNameText
                        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter }
                        visible: window.healthLevel === "ok"
                        text: Core.appName
                        font.pixelSize: Theme.fontNormal
                        font.weight: Font.Bold
                        color: Theme.text
                        elide: Text.ElideRight
                    }
                    RowLayout {
                        anchors.fill: parent
                        visible: window.healthLevel !== "ok"
                        opacity: window.pilotFlash
                        spacing: 4
                        IconLabel {
                            visible: window.healthLevel === "warning"
                            icon: Theme.iconWarning
                            size: 11
                            color: window.pilotText
                        }
                        Text {
                            Layout.fillWidth: true
                            text: Core.health.summary
                            font.pixelSize: Theme.fontNormal
                            font.weight: Font.Bold
                            color: window.pilotText
                            elide: Text.ElideRight
                        }
                        Text {
                            visible: Core.health.count > 1
                            Layout.minimumWidth: implicitWidth
                            text: "+" + (Core.health.count - 1)
                            font.pixelSize: Theme.fontNormal
                            font.weight: Font.Bold
                            color: window.pilotText
                        }
                    }
                }
                // (Parte 2 · 3b, w6b) the line of the show and, after it, «·
                // sin segunda copia» in the warning colour while the last Save
                // has no copy in the second folder (Core.backup.showPending).
                // Outside showLine: the room of the title (titleRoom) never
                // counts it, so the file buttons never move. Placed by hand,
                // not by a layout: its width follows the column's, which a
                // layout inside the column can't follow without rearranging it
                Item {
                    Layout.fillWidth: true
                    implicitHeight: showLine.implicitHeight
                    RowLayout {
                        id: showLine
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, parent.width - (backupTag.visible ? backupTag.width : 0))
                        spacing: 0
                        // the show mode, before the show
                        Text {
                            id: showModeText
                            visible: Core.settings.showMode
                            text: qsTr("Show mode") + " · "
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.Bold
                            color: window.healthLevel === "error" ? window.pilotText : Theme.readableOn(Theme.warning, Theme.surface)
                        }
                        Text {
                            id: showNameText
                            Layout.fillWidth: true
                            text: (Core.modified ? "● " : "") + Core.showTitle
                                  + (Core.lastAutosave.length ? "  ·  " + qsTr("recovery copy %1").arg(Core.lastAutosave) : "")
                            font.pixelSize: Theme.fontSmall
                            // (on the red of an error: the text of the red)
                            color: window.healthLevel === "error" ? window.pilotText
                                                                  : Core.modified ? Theme.warning : Theme.textDim
                            elide: Text.ElideRight
                        }
                    }
                    Text {
                        id: backupTag
                        // its width: what the name leaves, or 45 % of the room
                        // after the show mode (the name is shortened for it),
                        // never more: nothing goes over the file buttons. Too
                        // short to be read (a narrow bar in show mode): not
                        // shown; the pilot says it
                        readonly property real room: parent.width - (showModeText.visible ? showModeText.implicitWidth : 0)
                        readonly property real fits: Math.max(0, Math.min(implicitWidth, Math.max(room - showNameText.implicitWidth, room * 0.45)))
                        x: showLine.width
                        anchors.verticalCenter: parent.verticalCenter
                        width: fits
                        visible: Core.backup.showPending && fits >= 48
                        text: "  ·  " + qsTr("no second copy")
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                        color: window.healthLevel === "error" ? window.pilotText : Theme.readableOn(Theme.warning, Theme.surface)
                        elide: Text.ElideRight
                    }
                }
            }

            Row {
                // (its room goes to the title in the kiosk: titleRoom)
                id: fileButtons
                visible: !window.locked
                spacing: 2
                // (the setup locked: only Save, as Ctrl+S)
                AppButton { iconGlyph: Theme.iconFile; flat: true; enabled: !window.setupLocked; ToolTip.text: qsTr("New show (Ctrl+N)"); ToolTip.visible: hovered; onClicked: window.whenSaved(() => Core.newShow(), "new") }
                AppButton { objectName: "openButton"; iconGlyph: Theme.iconOpen; flat: true; enabled: !window.setupLocked; ToolTip.text: qsTr("Open (Ctrl+O)"); ToolTip.visible: hovered; onClicked: window.whenSaved(() => openDialog.start(), "open") }
                AppButton {
                    id: recentButton
                    text: "▾"
                    flat: true
                    enabled: !window.setupLocked
                             && (Core.settings.recentShows.length > 0 || window.exampleShows.length > 0
                                 || Core.startup.asideCopies.length > 0 || Core.versions.count > 0)
                    ToolTip.text: qsTr("Recent shows, previous versions and examples")
                    // (not under the menu it opens below it)
                    ToolTip.visible: hovered && !recentMenu.visible
                    // (the versions read again in the background: the menu
                    // shows the last list until the new one comes)
                    onClicked: {
                        Core.versions.refresh()
                        recentMenu.popupBelow(recentButton)
                    }

                    // the shows opened last (the one open now ticked, its
                    // path beside it with the mouse on it), the previous
                    // versions of the show and the examples in submenus
                    ActionMenu {
                        id: recentMenu
                        Instantiator {
                            model: Core.settings.recentShows
                            delegate: ActionMenuItem {
                                required property string modelData
                                text: modelData.substring(modelData.lastIndexOf("/") + 1)
                                glyph: Theme.iconFile
                                selected: modelData === Core.fileName
                                // (two shows of the same name in two folders; a
                                // zero-width space after each folder: a long
                                // path breaks there, the file name stays whole)
                                tip: Qt.platform.os === "windows" ? modelData.replace(/\//g, "\\​") : modelData.replace(/\//g, "/​")
                                // (a path with '#' or '%' stays a path)
                                // (w4fix: the menu closed first: the show that
                                // opens reorders the list, which takes this
                                // entry out before the menu would close)
                                onTriggered: {
                                    const url = Core.localFileUrl(modelData)
                                    recentMenu.dismiss()
                                    window.whenSaved(() => window.openShow(url), "open")
                                }
                            }
                            onObjectAdded: (index, object) => recentMenu.insertItem(index, object)
                            onObjectRemoved: (index, object) => recentMenu.removeItem(object)
                        }
                        MenuSection { shown: Core.settings.recentShows.length > 0 }
                        // the previous versions of the show open (Parte 2 ·
                        // 3a: each Save keeps the file it replaces, in
                        // «Versiones» beside the show), the newest first, the
                        // one open ticked. The list is the last one read in
                        // the background: the menu never reads the disk
                        ActionMenu {
                            id: versionsMenu
                            readonly property bool none: Core.versions.listed && Core.versions.count === 0
                            title: qsTr("Previous versions")
                            glyph: Theme.iconClock
                            enabled: !none
                            // (w3fix: with the versions off, no Save keeps one)
                            hint: none ? (Core.settings.versionsEnabled ? qsTr("Each Save will keep the previous version here")
                                                                        : qsTr("Previous versions are switched off (Options)"))
                                       : ""
                            // (w3fix) the folder first: with many versions the
                            // list is taller than the window, and scrolls
                            ActionMenuItem {
                                text: qsTr("Open the versions folder")
                                glyph: Theme.iconFolderOpen
                                enabled: Core.versions.folder.length > 0
                                onTriggered: Core.versions.openFolder()
                            }
                            MenuSection {}
                            // (until the first list of this show comes)
                            ActionMenuItem {
                                shown: !Core.versions.listed
                                enabled: false
                                text: qsTr("Looking…")
                                glyph: Theme.iconSearch
                            }
                            Instantiator {
                                model: Core.versions.list
                                delegate: ActionMenuItem {
                                    required property var modelData
                                    // «Ayer 23:15 · 1.1.0»: saved by another version
                                    text: modelData.label + (modelData.savedWith.length > 0 ? " · " + modelData.savedWith : "")
                                    glyph: Theme.iconFile
                                    selected: modelData.current
                                    tip: modelData.name
                                    // (the changes of the show open asked first; in
                                    // show mode the button held, as Open)
                                    // (w4fix: both menus closed first: the list
                                    // read again takes this entry out before
                                    // they would close)
                                    onTriggered: {
                                        const url = modelData.url
                                        versionsMenu.dismiss()
                                        window.whenSaved(() => window.openVersion(url), "open")
                                    }
                                }
                                // (after the folder, its section and «Looking…»)
                                onObjectAdded: (index, object) => versionsMenu.insertItem(index + 3, object)
                                onObjectRemoved: (index, object) => versionsMenu.removeItem(object)
                            }
                        }
                        // the unsaved changes an answer after a crash didn't
                        // use, kept aside (Parte 2 · 2): never deleted but by
                        // «Discard the copy», the next Save of their show or
                        // 30 days. The list is kept: the menu never reads the disk
                        ActionMenu {
                            id: copiesMenu
                            title: qsTr("Recovery copies")
                            glyph: Theme.iconUndo
                            enabled: Core.startup.asideCopies.length > 0
                            Instantiator {
                                model: Core.startup.asideCopies
                                delegate: ActionMenuItem {
                                    required property var modelData
                                    text: modelData.title
                                    glyph: Theme.iconFile
                                    hint: modelData.time ? modelData.time.toLocaleString(Qt.locale(), Locale.ShortFormat) : ""
                                    onTriggered: recoveryCopyDialog.ask(modelData)
                                }
                                onObjectAdded: (index, object) => copiesMenu.insertItem(index, object)
                                onObjectRemoved: (index, object) => copiesMenu.removeItem(object)
                            }
                        }
                        // the example shows installed with the program (the
                        // Examples folder next to it)
                        ActionMenu {
                            id: examplesMenu
                            title: qsTr("Examples")
                            glyph: Theme.iconFolder
                            enabled: window.exampleShows.length > 0
                            Instantiator {
                                model: window.exampleShows
                                delegate: ActionMenuItem {
                                    required property var modelData
                                    text: modelData.name
                                    glyph: Theme.iconFile
                                    onTriggered: window.whenSaved(() => window.openShow(modelData.url), "open")
                                }
                                onObjectAdded: (index, object) => examplesMenu.insertItem(index, object)
                                onObjectRemoved: (index, object) => examplesMenu.removeItem(object)
                            }
                        }
                    }
                }
                AppButton { objectName: "saveButton"; iconGlyph: Theme.iconSave; flat: true; ToolTip.text: qsTr("Save (Ctrl+S)"); ToolTip.visible: hovered; onClicked: window.saveOrAsk() }
                AppButton {
                    text: window.compactBar ? "" : qsTr("Save as…")
                    enabled: !window.setupLocked
                    iconGlyph: window.compactBar ? Theme.iconSaveAs : ""
                    flat: true
                    ToolTip.text: qsTr("Save as… (Ctrl+Shift+S)")
                    ToolTip.visible: hovered
                    ToolTip.delay: window.compactBar ? 0 : 500
                    onClicked: window.saveAs()
                }
            }

            // «Visualizador 3D»: only when its program is on this computer (or
            // it is linked), never in the kiosk. Off: opens it; else its menu.
            // Amber while it starts or the connection is lost
            AppButton {
                id: visualizerButton
                readonly property string linkState: Core.visualizer.state
                visible: !window.locked && (Core.visualizer.available || linkState !== "off")
                iconGlyph: Theme.iconCube
                flat: true
                highlighted: linkState !== "off"
                accentColor: linkState === "linked" ? Theme.accent : Theme.warning
                ToolTip.text: linkState === "linked" ? qsTr("3D visualizer: connected, it shows the DMX output of this computer")
                            : linkState === "starting" ? qsTr("3D visualizer: starting…")
                            : linkState === "lost" ? qsTr("3D visualizer: the connection was lost, trying again…")
                            : qsTr("3D visualizer: see the show in 3D with the DMX output live")
                ToolTip.visible: hovered && !visualizerMenu.visible
                onClicked: linkState === "off" ? Core.visualizer.open() : visualizerMenu.popupBelow(visualizerButton)
                ActionMenu {
                    id: visualizerMenu
                    ActionMenuItem {
                        text: qsTr("Open this show in the 3D visualizer")
                        glyph: Theme.iconOpen
                        enabled: visualizerButton.linkState === "linked" && Core.fileName !== ""
                        hint: Core.fileName === "" ? qsTr("Save the show first") : ""
                        onTriggered: {
                            // (with its project beside the show, the .mvr, that
                            // one opens: saving here changes nothing there)
                            if (Core.modified && Core.visualizer.opensShowFile())
                                window.showMessage(qsTr("The 3D visualizer opens the show as it was last saved: save it to see your changes there"), false, "", true)
                            Core.visualizer.openShow()
                        }
                    }
                    MenuSection {}
                    ActionMenuItem {
                        text: qsTr("Disconnect the 3D visualizer")
                        glyph: Theme.iconStop
                        onTriggered: Core.visualizer.unlink()
                    }
                }
            }

            Item { Layout.fillWidth: true }

            // how the buttons of the scenes act, always one of the two (GO
            // when the program starts): GO starts them and marks their
            // rhythm (each button shows the rhythm of its scene with steps),
            // Stop stops them
            Rectangle {
                Layout.preferredHeight: 46
                Layout.preferredWidth: pressRow.implicitWidth + 10
                radius: Theme.radiusSmall
                color: Theme.surfaceRaised
                border.color: Theme.border

                Row {
                    id: pressRow
                    anchors.centerIn: parent
                    spacing: 6

                    AppButton {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "GO"
                        iconGlyph: Theme.iconPlay
                        iconSize: 15
                        textSize: Theme.fontLarge
                        implicitHeight: 38
                        implicitWidth: Math.max(78, implicitContentWidth + leftPadding + rightPadding)
                        highlighted: Core.pressMode === "go"
                        accentColor: Theme.success
                        onClicked: Core.pressMode = "go"
                        MapTarget { target: ({ target: "pressGo" }) }
                        ToolTip.text: qsTr("GO: a press of a scene starts it, and the next ones mark its rhythm (it never stops it)")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                    }
                    AppButton {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Stop")
                        iconGlyph: Theme.iconStop
                        iconSize: 15
                        textSize: Theme.fontLarge
                        implicitHeight: 38
                        implicitWidth: Math.max(78, implicitContentWidth + leftPadding + rightPadding)
                        highlighted: Core.pressMode === "stop"
                        accentColor: Theme.danger
                        onClicked: Core.pressMode = "stop"
                        MapTarget { target: ({ target: "pressStop" }) }
                        ToolTip.text: qsTr("Stop: a press of a scene stops it")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                    }
                }
            }

            // BeatGO and the audio pulses
            Rectangle {
                Layout.preferredHeight: 36
                Layout.preferredWidth: beatRow.implicitWidth + 16
                radius: Theme.radiusSmall
                color: Theme.surfaceRaised
                border.color: Theme.border

                Row {
                    id: beatRow
                    anchors.centerIn: parent
                    spacing: 8

                    // BeatGO: scenes driven by BeatGO go to their next division
                    AppButton {
                        id: beatGoButton
                        anchors.verticalCenter: parent.verticalCenter
                        text: "BeatGO"
                        implicitHeight: 28
                        onPressed: Core.drive.beatGo()
                        MapTarget { target: ({ target: "beatgo" }) }
                        ToolTip.text: qsTr("Next division of the scenes driven by BeatGO (G)")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        Connections {
                            target: Core.drive
                            function onBeatGoTriggered() { beatGoFlash.restart() }
                        }
                        Rectangle {
                            id: beatGoGlow
                            anchors.fill: parent
                            radius: Theme.radiusSmall
                            color: Theme.warning
                            opacity: 0
                            NumberAnimation on opacity { id: beatGoFlash; running: false; from: 0.6; to: 0; duration: 200 }
                        }
                    }
                    // pulses from the audio input: a level meter with its threshold
                    AppButton {
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Pulse")
                        implicitHeight: 28
                        highlighted: Core.drive.pulseEnabled
                        accentColor: Theme.warning
                        onClicked: Core.drive.pulseEnabled = !Core.drive.pulseEnabled
                        ToolTip.text: qsTr("Listen to the audio input: each peak over the line moves the scenes driven by Pulse")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                    }
                    Rectangle {
                        id: pulseMeter
                        visible: Core.drive.pulseEnabled
                        anchors.verticalCenter: parent.verticalCenter
                        width: 90
                        height: 18
                        radius: 3
                        color: Theme.background
                        border.color: Theme.border

                        Rectangle {
                            x: 1; y: 1
                            height: parent.height - 2
                            width: (parent.width - 2) * Core.drive.level
                            radius: 2
                            color: Core.drive.level >= Core.drive.threshold ? Theme.warning : Theme.success
                        }
                        // the threshold: drag it
                        Rectangle {
                            x: (parent.width - 2) * Core.drive.threshold
                            width: 2
                            height: parent.height
                            color: Theme.text
                        }
                        MouseArea {
                            anchors.fill: parent
                            onPressed: (ev) => Core.drive.threshold = Math.max(0.01, Math.min(1, ev.x / width))
                            onPositionChanged: (ev) => { if (pressed) Core.drive.threshold = Math.max(0.01, Math.min(1, ev.x / width)) }
                        }
                        Connections {
                            target: Core.drive
                            function onPulseTriggered() { pulseFlash.restart() }
                        }
                        Rectangle {
                            anchors.fill: parent
                            radius: 3
                            color: "transparent"
                            border.color: Theme.warning
                            border.width: 2
                            opacity: 0
                            NumberAnimation on opacity { id: pulseFlash; running: false; from: 1; to: 0; duration: 200 }
                        }
                    }
                }
            }

            // screen lock: screens that need a password
            AppButton {
                visible: !window.locked
                iconGlyph: Core.settings.lockedScreens.length > 0 ? Theme.iconLock : Theme.iconUnlock
                highlighted: Core.settings.lockedScreens.length > 0
                accentColor: Theme.warning
                onClicked: Core.settings.lockedScreens.length > 0
                           ? lockDialog.openUnlock(() => Core.settings.lockedScreens = [])
                           : lockDialog.openLock()
                ToolTip.text: Core.settings.lockedScreens.length > 0 ? qsTr("Locked screens: click to unlock")
                                                                     : qsTr("Lock screens so nothing changes by mistake")
                ToolTip.visible: hovered
                ToolTip.delay: 500
            }

            // show mode: closing the program or opening another show waits
            // for a held button (lit while it is on; a locked SHOW shows it)
            AppButton {
                id: showModeButton
                iconGlyph: Theme.iconShield
                highlighted: Core.settings.showMode
                accentColor: Theme.warning
                enabled: !window.locked
                onClicked: Core.settings.showMode = !Core.settings.showMode
                ToolTip.text: Core.settings.showMode ? qsTr("Show mode: closing or opening another show asks to hold a button (click to turn it off)")
                                                     : qsTr("Show mode: closing or opening another show will ask to hold a button (click to turn it on)")
                ToolTip.visible: hovered
                ToolTip.delay: 500
            }

            // external control: learn mode, and a LED that blinks on each message in
            AppButton {
                id: learnButton
                visible: !window.locked
                iconGlyph: Theme.iconTarget
                highlighted: Core.mapping.learnMode
                accentColor: Theme.learn
                onClicked: Core.mapping.learnMode = !Core.mapping.learnMode
                ToolTip.text: qsTr("Learn mode: click a control of the app, then move the control of your MIDI/OSC device or press a key")
                ToolTip.visible: hovered
                ToolTip.delay: 500

                Rectangle {
                    id: inputLed
                    anchors { right: parent.right; top: parent.top; margins: 3 }
                    width: 7; height: 7; radius: 3.5
                    color: Theme.success
                    opacity: 0
                    Connections {
                        target: Core.mapping
                        function onActivityChanged() { inputLedAnim.restart() }
                    }
                    NumberAnimation { id: inputLedAnim; target: inputLed; property: "opacity"; from: 1; to: 0; duration: 250 }
                }
            }

            // running functions (on a short bar: the number alone; a very
            // narrow one with the button of the special effects: not there)
            Row {
                visible: !(window.tightBar && armRow.visible)
                spacing: 6
                HoverHandler { id: runningHover }
                ToolTip.text: qsTr("%n running", "", Core.runningFunctions)
                ToolTip.visible: window.compactBar && runningHover.hovered
                Rectangle {
                    width: 8; height: 8; radius: 4
                    anchors.verticalCenter: parent.verticalCenter
                    color: Core.runningFunctions > 0 ? Theme.success : Theme.textFaint
                }
                Text {
                    text: window.compactBar ? Core.runningFunctions : qsTr("%n running", "", Core.runningFunctions)
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                }
            }

            // grand master (a very narrow bar with the button of the special
            // effects: a bit shorter, so Stop all stays in sight at 1100 px)
            Rectangle {
                id: gmBox
                Layout.preferredWidth: window.tightBar && armRow.visible ? 136 : window.compactBar ? 150 : 190
                Layout.preferredHeight: 36
                radius: Theme.radiusSmall
                color: Theme.surfaceRaised
                border.color: Theme.border
                // the fixtures protected from it (house lights...): it doesn't
                // lower them. An anchor says so when the bar has room for it
                readonly property int gmProtected: Core.patch.grandMasterProtectedCount
                HoverHandler { id: gmHover }
                ToolTip.text: qsTr("The grand master doesn't lower %n fixture(s) protected from it", "", gmProtected)
                ToolTip.visible: gmHover.hovered && gmProtected > 0
                ToolTip.delay: 500

                RowLayout {
                    anchors { fill: parent; leftMargin: 10; rightMargin: 10 }
                    spacing: 8
                    Text { text: "GM"; color: Theme.textDim; font.weight: Font.Bold; font.pixelSize: Theme.fontSmall }
                    IconLabel {
                        visible: gmBox.gmProtected > 0 && !window.compactBar
                        icon: Theme.iconAnchor
                        size: 11
                        color: Theme.readable(Theme.accent, Theme.surfaceRaised)
                    }
                    HSlider {
                        id: gmSlider
                        objectName: "grandMaster"
                        fillColor: Core.grandMaster < 255 ? Theme.warning : Theme.accent
                        Layout.fillWidth: true
                        from: 0; to: 255; stepSize: 1
                        value: Core.grandMaster
                        resetValue: 255
                        // (a click on it leaves the keys to the page: the letters of the SHOW)
                        focusPolicy: Qt.TabFocus
                        onMoved: Core.grandMaster = value
                        MapTarget { target: ({ target: "grandMaster" }) }
                    }
                    Text {
                        Layout.preferredWidth: 34
                        horizontalAlignment: Text.AlignRight
                        text: Math.round(Core.grandMaster * 100 / 255) + "%"
                        color: Core.grandMaster < 255 ? Theme.warning : Theme.text
                        font.family: Theme.monoFamily
                        font.pixelSize: Theme.fontSmall
                    }
                }
            }

            // the manual, on the page on screen
            AppButton {
                text: "?"
                flat: true
                font.weight: Font.Bold
                ToolTip.text: qsTr("Manual (F12)")
                ToolTip.visible: hovered
                onClicked: window.showHelp()
            }
            // the protected special effects (only in a show that has some;
            // also locked): they fire only armed. Armed: red, with the time
            // until they disarm by themselves, glowing while one fires; ▾ the
            // last fires and what waits for a release
            Row {
                id: armRow
                visible: Core.safety.hasProtected || Core.safety.armed
                spacing: 2
                AppButton {
                    id: armButton
                    readonly property bool armed: Core.safety.armed
                    readonly property bool firing: Core.safety.firing.length > 0
                    anchors.verticalCenter: parent.verticalCenter
                    // (a shorter bar: the time alone, the banner says they are armed)
                    text: window.narrowBar ? ""
                          : armed ? (Theme.disarmClock(Core.safety.disarmIn).length === 0 ? qsTr("ARMED")
                                     : window.compactBar ? Theme.disarmClock(Core.safety.disarmIn) : qsTr("ARMED") + " · " + Theme.disarmClock(Core.safety.disarmIn))
                          : window.compactBar ? qsTr("Arm") : qsTr("Arm effects")
                    iconGlyph: Theme.iconFire
                    primary: armed
                    accentColor: Theme.danger
                    onClicked: Core.safety.toggleArmed()
                    ToolTip.text: armed
                        ? qsTr("Special effects armed: click to disarm. Stop all, Blackout and opening another show disarm them too")
                          + (Theme.disarmClock(Core.safety.disarmIn).length > 0 ? " · " + qsTr("they disarm by themselves in %1 without a fire").arg(Theme.disarmClock(Core.safety.disarmIn)) : "")
                        : qsTr("Arm the special effects: the protected ones (CO2, flames, sparks, confetti) only fire armed, from scenes, cuelists and chasers")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    MapTarget { target: ({ target: "armEffects" }) }
                    // (a glow that pulses while one fires)
                    Rectangle {
                        anchors { fill: parent; margins: -3 }
                        radius: Theme.radiusSmall + 3
                        color: "transparent"
                        border.color: Theme.warning
                        border.width: 2
                        visible: armButton.firing
                        SequentialAnimation on opacity {
                            running: armButton.firing
                            loops: Animation.Infinite
                            NumberAnimation { from: 1; to: 0.25; duration: 300 }
                            NumberAnimation { from: 0.25; to: 1; duration: 300 }
                        }
                    }
                }
                AppButton {
                    id: armMore
                    anchors.verticalCenter: parent.verticalCenter
                    text: "▾"
                    flat: true
                    implicitWidth: window.narrowBar ? 20 : 26
                    leftPadding: 2
                    rightPadding: 2
                    ToolTip.text: qsTr("The last fires and what waits for a release")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: firesPopup.opened ? firesPopup.close() : firesPopup.open()
                    EffectsPopup {
                        id: firesPopup
                        objectName: "effectsPopup"
                        y: armMore.height + 6
                        x: armMore.width - width
                        locked: window.locked
                        onPatchWanted: window.goTo(window.pagePatch)
                    }
                }
            }
            AppButton {
                id: blackoutButton
                text: window.narrowBar ? "" : qsTr("Blackout")
                iconGlyph: Theme.iconPower
                highlighted: Core.blackout
                accentColor: Theme.danger
                onClicked: Core.blackout = !Core.blackout
                // (a fade to black runs: Blackout comes at its end, the button now)
                ToolTip.text: Core.safety.fadingToBlack ? qsTr("Fading to black: Blackout comes at its end (Blackout now: at once)")
                              : window.narrowBar ? qsTr("Blackout") + " (Ctrl+B)" : "Ctrl+B"
                ToolTip.visible: hovered || Core.safety.fadingToBlack
                MapTarget { target: ({ target: "blackout" }) }
                // the fade to black: how far down it is
                Rectangle {
                    id: fadeBlackStrip
                    property real progress: 0
                    visible: Core.safety.fadingToBlack
                    anchors { left: parent.left; bottom: parent.bottom; leftMargin: 3; bottomMargin: 2 }
                    width: (parent.width - 6) * progress
                    height: 3
                    radius: 1.5
                    color: Theme.readable(Theme.danger, Theme.surface)
                    // (started here, with the time of the fade that starts)
                    NumberAnimation { id: fadeBlackRun; target: fadeBlackStrip; property: "progress"; from: 0; to: 1 }
                    onVisibleChanged: {
                        fadeBlackRun.stop()
                        if (visible) {
                            fadeBlackRun.duration = Math.max(1, Core.safety.fadeToBlackMs)
                            fadeBlackRun.start()
                        }
                    }
                }
            }
            AppButton {
                text: window.narrowBar ? "" : qsTr("Stop all")
                iconGlyph: Theme.iconStop
                accentColor: Theme.danger
                primary: true
                objectName: "stopAllButton"
                onClicked: Core.stopAll()
                // (Stop all with a fade: Esc again stops at once)
                ToolTip.text: Core.stopFading ? qsTr("Fading out: Esc again stops at once")
                              : window.narrowBar ? qsTr("Stop all") + " (Esc)" : "Esc"
                ToolTip.visible: hovered || Core.stopFading
                MapTarget { target: ({ target: "stopAll" }) }
                // the fade of Stop all: how far it is
                Rectangle {
                    id: stopFadeStrip
                    property real progress: 0
                    visible: Core.stopFading
                    anchors { left: parent.left; bottom: parent.bottom; leftMargin: 3; bottomMargin: 2 }
                    width: (parent.width - 6) * progress
                    height: 3
                    radius: 1.5
                    color: Theme.textOn(Theme.fill(Theme.danger))
                    // (started here, with the time of the fade that starts)
                    NumberAnimation { id: stopFadeRun; target: stopFadeStrip; property: "progress"; from: 0; to: 1 }
                    onVisibleChanged: {
                        stopFadeRun.stop()
                        if (visible) {
                            stopFadeRun.duration = Math.max(1, Core.stopFadeMs)
                            stopFadeRun.start()
                        }
                    }
                }
            }
        }

        // (Parte 2 · 5) over the logo and the title, the health pilot: a
        // click opens its list (also in the kiosk), the pointer its lines;
        // learn mode maps a pad to it (Alt+click: a button of the SHOW)
        Item {
            id: pilotArea
            x: pilotBack.x
            y: pilotBack.y
            width: pilotBack.width
            height: pilotBack.height
            HoverHandler { id: pilotHover; cursorShape: Qt.PointingHandCursor }
            ToolTip.text: healthPopup.tipText()
            ToolTip.visible: pilotHover.hovered && !healthPopup.visible
            ToolTip.delay: 500
            MouseArea {
                anchors.fill: parent
                // (a press on it while its list is open closes the list:
                // the list's own close on a press outside, not again open)
                property bool wasOpen: false
                onPressed: wasOpen = healthPopup.opened || Date.now() - healthPopup.closedAt < 300
                onClicked: if (!wasOpen) healthPopup.open()
            }
            MapTarget { target: ({ target: "health" }) }
            HealthPopup {
                id: healthPopup
                x: 0
                y: parent.height + 4
                locked: window.locked
                onProblemWanted: (problem) => window.openHealthProblem(problem)
            }
        }
    }

    /* ****************************************************************
     * Navigation rail + pages
     * ****************************************************************/
    RowLayout {
        id: pagesRow
        anchors.fill: parent
        spacing: 0

        Rectangle {
            id: navRail
            Layout.fillHeight: true
            Layout.preferredWidth: window.locked ? 0 : 88
            visible: !window.locked
            color: Theme.background

            // (barra de pestañas · ola 1) the tabs of this computer; a short
            // window: shorter tabs, so the version stays in sight, and
            // scrolling once they are 48 px
            NavRail {
                id: navTabs
                anchors { top: parent.top; topMargin: 10; left: parent.left; right: parent.right }
                height: Math.max(48, navRail.height - 56 - versionText.extraHeight)
                tabs: window.railTabs
                hiddenTabs: window.railOff
                currentId: window.railShownId
                showPages: window.railShowPages
                changed: window.railCustomized
                onPageWanted: (id) => window.goToId(id)
                onHideWanted: (id, off) => window.hideTab(id, off)
                onMoveWanted: (id, delta) => window.moveTab(id, delta)
                onCustomizeWanted: window.customizeRail()
                onResetWanted: window.resetRail()
                onNewPageWanted: (kind) => window.newShowPage(kind)
                windowTabs: secondWindow.views.map(p => p.id)
                onWindowWanted: (id) => window.openInWindow(id)
            }

            // the processor the application takes: a warning colour when the
            // output may not keep its pace
            Text {
                anchors { bottom: versionText.top; bottomMargin: 3; horizontalCenter: parent.horizontalCenter }
                visible: Core.cpuLoad >= 0
                text: qsTr("CPU %1 %").arg(Core.cpuLoad)
                color: Core.cpuLoad >= 90 ? Theme.readableOn(Theme.danger, Theme.background)
                     : Core.cpuLoad >= 70 ? Theme.readableOn(Theme.warning, Theme.background) : Theme.textFaint
                font.pixelSize: 10
                font.weight: Core.cpuLoad >= 70 ? Font.Bold : Font.Normal
                HoverHandler { id: cpuHover }
                ToolTip.visible: cpuHover.hovered
                // (Parte 2 · 5: and the whole computer, all its programs)
                ToolTip.text: qsTr("Processor used by DMX Total Control (all the cores of the computer). Above 70 % the output may lose its pace: close other programs or stop some effects.")
                              + (Core.systemCpuLoad >= 0 ? "\n" + qsTr("The whole computer: %1 %").arg(Core.systemCpuLoad) : "")
            }
            Text {
                id: versionText
                anchors { bottom: parent.bottom; bottomMargin: 10; horizontalCenter: parent.horizontalCenter }
                text: "v" + Core.appVersion
                      // (w7: a test copy, «· prueba» in the warning colour; on
                      // a line of its own when the rail is too narrow)
                      + (Core.testCopy ? " <font color=\"" + Theme.readableOn(Theme.warning, Theme.background)
                                         + "\">·&nbsp;" + qsTr("test") + "</font>" : "")
                textFormat: Core.testCopy ? Text.StyledText : Text.PlainText
                width: Core.testCopy ? Math.min(implicitWidth, navRail.width - 8) : implicitWidth
                wrapMode: Core.testCopy ? Text.Wrap : Text.NoWrap
                horizontalAlignment: Text.AlignHCenter
                color: Theme.textFaint
                font.pixelSize: 10
                // (the room of the buttons above: a second line is taken from it)
                readonly property real extraHeight: Core.testCopy && lineCount > 1 ? height - height / lineCount : 0
            }

            Rectangle {
                width: 1
                color: Theme.border
                anchors { top: parent.top; bottom: parent.bottom; right: parent.right }
            }
        }

        // the bars above the pages, then the pages. (w10a) A bar that came or
        // moved (a bar above it came, went or changed its height) takes no
        // click on its × and its buttons for 500 ms, but the show stop and
        // «Disarm» (moveGuard: false); the page, 500 ms after a bar closed
        // by hand went (barClosedByHand, pageGuard). The top bar never moves
        ColumnLayout {
            id: barColumn
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // the show stop: the first, big, on every page (also locked and
            // full screen). Held a second (the button, a pad, the phone) or
            // Pause pressed twice it goes, as it came: the backend counts the time
            StatusBanner {
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: Core.safety.showStop
                level: "danger"
                big: true
                icon: Theme.iconHand
                text: qsTr("SHOW STOP") + (Core.safety.keyPending ? "  ·  " + qsTr("Press Pause again to take it away") : "")
                progress: Core.safety.holding ? window.holdProgress : -1
                // (w10a: it makes the show safer, it always answers)
                moveGuard: false
                HoldButton {
                    text: qsTr("Hold to release")
                    iconGlyph: Theme.iconHand
                    implicitHeight: 36
                    holdMs: Core.safety.holdMs
                    // (pressed and let go: the backend toggles, not held().
                    // w10a: released by the hold, the page is not guarded:
                    // barClosedByHand)
                    onHoldingChanged: Core.safety.holdShowStop(holding)
                    // (taken away: empty again for the next time)
                    onVisibleChanged: if (!visible) reset()
                }
            }
            // held to put it (a pad, a button): how far the hold is; Pause
            // pressed once: the second press is waited for
            StatusBanner {
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: (Core.safety.holding || Core.safety.keyPending) && !Core.safety.showStop
                level: "warning"
                icon: Theme.iconHand
                text: Core.safety.holding ? qsTr("Show stop: keep holding…") : qsTr("Show stop: press Pause again to put it")
                progress: Core.safety.holding ? window.holdProgress : -1
            }
            // the special effects armed: big, on every page (also locked and
            // full screen), what fires or waits for a release; one click
            // disarms (the safe way)
            StatusBanner {
                id: armedBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: Core.safety.armed
                level: "danger"
                big: true
                icon: Theme.iconFire
                text: qsTr("SPECIAL EFFECTS ARMED")
                      + (Core.safety.firing.length > 0 ? "  ·  " + qsTr("Firing: %1").arg(Theme.effectNames(Core.safety.firing))
                         : Core.safety.waiting.length > 0 ? "  ·  " + qsTr("Waiting for a release: %1").arg(Theme.effectNames(Core.safety.waiting))
                         : "")
                // (w10a: «Disarm» makes the show safer, it always answers)
                moveGuard: false
                AppButton {
                    text: qsTr("Disarm")
                    iconGlyph: Theme.iconPower
                    implicitHeight: 36
                    onClicked: {
                        Core.safety.disarm()
                        window.barClosedByHand(armedBar)
                    }
                }
            }
            // a show with safety settings of a newer DMX Total Control, which
            // this one doesn't apply (Parte 2 · 3a): with the banners of the
            // safety, also in the locked SHOW, until «Understood» (then the
            // bar goes; newerShowSafety stays until another show: the pilot
            // of the health keeps it red, seen)
            StatusBanner {
                id: newerSafetyBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                // (w4fix: a moment more after «Understood», in its place)
                visible: (Core.newerShowSafety && !Core.newerShowSafetyAcknowledged) || window.newerSafetyBarHeld
                level: "danger"
                icon: Theme.iconShield
                // (read whole: what to do is at its end. w3fix: once the show
                // was saved without them, where they still are: updating
                // the program doesn't bring them back to the file saved)
                wrap: true
                text: !Core.newerShowSafetyDropped
                      ? qsTr("This show has safety settings of a newer version that this one doesn't apply (special effects, parked channels, show stop, protection from the grand master): update DMX Total Control before the show")
                      : Core.newerShowSafetyKeptIn.length > 0
                        ? qsTr("This show was saved without the safety settings of a newer version, which this one doesn't apply (special effects, parked channels, show stop, protection from the grand master): they are only in “%1”. Updating DMX Total Control doesn't bring them back to this show").arg(Core.newerShowSafetyKeptIn)
                        : qsTr("This show was saved without the safety settings of a newer version, which this one doesn't apply (special effects, parked channels, show stop, protection from the grand master): they are only in its previous version, in «Previous versions». Updating DMX Total Control doesn't bring them back to this show")
                AppButton {
                    text: qsTr("Understood")
                    implicitHeight: 28
                    focusPolicy: Qt.NoFocus
                    // (kept while the bar is held: its height doesn't change)
                    enabled: !window.newerSafetyBarHeld
                    opacity: window.newerSafetyBarHeld ? 0 : 1
                    onClicked: {
                        window.newerSafetyAcknowledgedAt = Date.now()
                        window.newerSafetyBarHeld = true
                        newerSafetyBarRelease.restart()
                        Core.acknowledgeNewerShowSafety()
                        // (w10fix: held in its place, the page isn't guarded)
                        window.barClosedByHand(newerSafetyBar)
                    }
                }
            }
            // what played before an unexpected close (Parte 2 · 2), once its
            // dialog is answered «Not now»: brought back with its button, the
            // pad or the SHOW button «Bring back», Ctrl+Z or the phone, until
            // something is started by hand, another show, 30 minutes or ×
            StatusBanner {
                id: resumeBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                // (w2fix: a moment more once it ended, in its place: resumeBarHeld)
                visible: (Core.liveResume.offered || window.resumeBarHeld) && !crashDialog.visible
                level: "info"
                icon: Theme.iconUndo
                dismissible: true
                text: Core.liveResume.offered
                      ? qsTr("Before the program closed (%1): %2").arg(crashDialog.clock(Core.liveResume.closedAt)).arg(Core.liveResume.summary)
                        + "  ·  " + (window.recallKey ? qsTr("Back to what was playing (Ctrl+Z)") : qsTr("Back to what was playing"))
                      : window.resumeBarHeldText
                onDismissed: {
                    if (Core.liveResume.offered)
                        Core.liveResume.decline()
                    window.resumeBarHeld = false
                }
                onClosedByHand: window.barClosedByHand(resumeBar)
                onVisibleChanged: {
                    if (visible && Core.liveResume.offered) {
                        window.resumeBarShownAt = Date.now()
                        // (the pad, a key, the phone in its first 500 ms: no answer)
                        Core.liveResume.markAsked()
                    }
                }
                AppButton {
                    // (kept while the bar stays: its height doesn't change)
                    enabled: Core.liveResume.offered
                    opacity: Core.liveResume.offered ? 1 : 0
                    text: qsTr("Back")
                    iconGlyph: Theme.iconUndo
                    primary: true
                    implicitHeight: 28
                    focusPolicy: Qt.NoFocus
                    // (a tap where the bar came, right after, does nothing;
                    // w2fix: the changes of the show it replaces asked first)
                    onClicked: {
                        if (Date.now() - window.resumeBarShownAt < 500)
                            return
                        window.resumeBack()
                        // (w10fix: held on a live page, or «Save changes?»
                        // first: the page isn't guarded)
                        window.barClosedByHand(resumeBar)
                    }
                }
            }
            // what Stop all (or Release groups) stopped: brought back with
            // its button, or Ctrl+Z, while its strip runs (also in the
            // kiosk). A bar above the page, never over its buttons
            StatusBanner {
                id: recallBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: Core.recall.available && !window.recallHidden
                level: "info"
                icon: Theme.iconUndo
                dismissible: true
                text: (Core.recall.reason === "releaseGroups" ? qsTr("Released: %1") : qsTr("Stopped: %1")).arg(Core.recall.summary)
                      + "  ·  " + (window.recallKey ? qsTr("Bring back what was playing (Ctrl+Z)") : qsTr("Bring back what was playing"))
                progress: window.recallLeft
                onDismissed: window.recallHidden = true
                onClosedByHand: window.barClosedByHand(recallBar)
                AppButton {
                    text: qsTr("Bring back")
                    iconGlyph: Theme.iconUndo
                    primary: true
                    implicitHeight: 28
                    focusPolicy: Qt.NoFocus
                    // (a second panic tap where the bar came does nothing)
                    onClicked: {
                        if (Date.now() - window.recallShownAt < 500)
                            return
                        Core.recall.recall()
                        window.barClosedByHand(recallBar)
                    }
                }
            }
            // a previous version open (Parte 2 · 3a), untitled: its show's
            // file untouched. Back to it (a Save over the show, asked first),
            // saved with another name, or the show itself. Only on the setup
            // pages (w4a: on the SHOW, Live and the kiosk a toast said it when
            // it opened); with the setup locked, only said
            StatusBanner {
                id: versionBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: Core.isVersion && !window.livePage
                level: "info"
                icon: Theme.iconClock
                wrap: true
                text: window.versionText()
                // (also when it comes with a change of page: the 500 ms guard)
                onVisibleChanged: if (visible) window.versionBarShownAt = Date.now()
                AppButton {
                    text: qsTr("Back to this version")
                    iconGlyph: Theme.iconUndo
                    primary: true
                    implicitHeight: 28
                    focusPolicy: Qt.NoFocus
                    enabled: !window.setupLocked
                    // (w3fix: the show looked for again, for what the
                    // question says: kept, or written there as a new file)
                    onClicked: {
                        if (window.barsGuarded())
                            return
                        Core.refreshVersionOrigin()
                        restoreDialog.open()
                    }
                }
                AppButton {
                    text: qsTr("Save as…")
                    implicitHeight: 28
                    focusPolicy: Qt.NoFocus
                    enabled: !window.setupLocked
                    onClicked: if (!window.barsGuarded()) window.saveAs()
                }
                // (disabled when the show is gone: why, with the mouse on it)
                Item {
                    implicitWidth: openCurrentButton.implicitWidth
                    implicitHeight: openCurrentButton.implicitHeight
                    AppButton {
                        id: openCurrentButton
                        anchors.fill: parent
                        text: qsTr("Open the current show")
                        implicitHeight: 28
                        focusPolicy: Qt.NoFocus
                        enabled: Core.versionOriginExists && !window.setupLocked
                        onClicked: {
                            if (window.barsGuarded())
                                return
                            window.openOriginal()
                            // (w10fix: «Save changes?» or the hold of show
                            // mode first: the page isn't guarded)
                            window.barClosedByHand(versionBar)
                        }
                    }
                    HoverHandler { id: openCurrentHover }
                    ToolTip.visible: openCurrentHover.hovered && !Core.versionOriginExists
                    ToolTip.text: qsTr("“%1” is no longer in its folder").arg(window.versionShowName())
                }
            }
            // a show saved by a newer DMX Total Control (Parte 2 · 3a): with
            // parts this one doesn't know (saving over it drops them: Save as
            // proposes another name), or only of a newer version. Hidden (×)
            // until another show; only on the setup pages (w4a: on the SHOW,
            // Live and the kiosk a toast said it when it opened)
            StatusBanner {
                id: newerFormatBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: Core.newerShow === "format" && !window.newerFormatHidden && !window.livePage
                level: "warning"
                dismissible: true
                wrap: true
                text: window.newerFormatText()
                // (w4fix: right under the red bar, the 500 ms guard too)
                onDismissed: if (!window.barsGuarded()) window.newerFormatHidden = true
                onClosedByHand: window.barClosedByHand(newerFormatBar)
                AppButton {
                    text: qsTr("Save as…")
                    implicitHeight: 28
                    focusPolicy: Qt.NoFocus
                    enabled: !window.setupLocked
                    onClicked: if (!window.barsGuarded()) window.saveAs(null, window.newerSaveAsUrl())
                }
            }
            StatusBanner {
                id: newerVersionBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: Core.newerShow === "version" && !window.newerVersionHidden && !window.livePage
                level: "info"
                icon: Theme.iconFile
                dismissible: true
                wrap: true
                text: window.newerVersionText()
                // (w6fix: the × of the panel of the check can be over it)
                onDismissed: if (!window.barsGuarded()) window.newerVersionHidden = true
                onClosedByHand: window.barClosedByHand(newerVersionBar)
            }
            // the start after a session that didn't end cleanly, when it has
            // nothing to answer (Parte 2 · 2): how it closed; a safe start
            StatusBanner {
                id: crashNoticeBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: crashDialog.notice.length > 0
                level: Core.startup.endKind === "fault" ? "warning" : "info"
                icon: Theme.iconWarning
                dismissible: true
                text: crashDialog.notice
                onDismissed: crashDialog.notice = ""
                onClosedByHand: window.barClosedByHand(crashNoticeBar)
                AppButton {
                    visible: !window.locked
                    text: qsTr("Report the fault")
                    implicitHeight: 28
                    onClicked: crashReportDialog.openFor(Core.startup.previousLog)
                }
            }
            StatusBanner {
                id: safeNoticeBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: crashDialog.safeNotice.length > 0
                level: "warning"
                dismissible: true
                text: crashDialog.safeNotice
                onDismissed: crashDialog.safeNotice = ""
                onClosedByHand: window.barClosedByHand(safeNoticeBar)
            }
            // what the check of the setup found grave when the show opened
            // (Parte 2 · 6): on the setup pages, below the bars of a newer
            // show and (w6fix) below how the last session ended: it comes 3 s
            // after the show, by itself, and pushes down only the bars below
            // it; its buttons, and those of the bar of a new MIDI controller
            // right under it (controllerBarGuarded), take no click for 500 ms
            // after it came (the hand was on what was there). Red in show
            // mode. It goes by itself once nothing grave is left, with ×, or
            // with the next show. On the SHOW, Live and the kiosk no bar (it
            // would move the buttons under the operator's hand): one toast
            // said it there (tellCheckNotice)
            StatusBanner {
                id: checkBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: Core.check.openNotice && !window.livePage
                level: Core.settings.showMode ? "danger" : "warning"
                icon: Theme.iconClipboardCheck
                dismissible: true
                wrap: true
                text: Core.check.openSummary
                onVisibleChanged: if (visible) window.checkBarShownAt = Date.now()
                onDismissed: if (!window.checkBarGuarded()) Core.check.dismissNotice()
                onClosedByHand: window.barClosedByHand(checkBar)
                AppButton {
                    text: qsTr("Check")
                    iconGlyph: Theme.iconClipboardCheck
                    implicitHeight: 28
                    focusPolicy: Qt.NoFocus
                    onClicked: if (!window.checkBarGuarded()) window.openSetupCheck()
                }
            }
            // a MIDI controller plugged in that the show doesn't use and may
            // want (Parte 2 · 4, D3): the last of the bars, only on the setup
            // pages (on the SHOW, Live and the kiosk it would move the
            // buttons under the operator's hand: a toast said it there,
            // tellControllerOffer, and the bar waits for a setup page; never
            // with the SHOW locked). «Enable» turns on its input and its
            // LEDs, as Mappings › Devices does (the show changes: with the
            // setup locked, its password first). Never enabled by itself
            StatusBanner {
                id: controllerBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: window.newControllerKey.length > 0 && !window.livePage
                level: "info"
                icon: Theme.iconPlug
                dismissible: true
                text: qsTr("New MIDI controller: %1").arg(window.newControllerName)
                // (also when it comes with a change of page: the 500 ms guard)
                onVisibleChanged: if (visible) window.newControllerShownAt = Date.now()
                onDismissed: if (!window.controllerBarGuarded()) window.dropControllerOffer()
                onClosedByHand: window.barClosedByHand(controllerBar)
                AppButton {
                    text: qsTr("Enable")
                    iconGlyph: Theme.iconPlug
                    primary: true
                    implicitHeight: 28
                    focusPolicy: Qt.NoFocus
                    onClicked: {
                        if (window.controllerBarGuarded())
                            return
                        const key = window.newControllerKey
                        window.whenSetupUnlocked(() => {
                            Core.mapping.setDeviceEnabled(key, true)
                            // (another one plugged in while the password
                            // was asked keeps its offer)
                            if (window.newControllerKey === key)
                                window.dropControllerOffer()
                        })
                        // (w10fix: the password first: the page isn't guarded)
                        window.barClosedByHand(controllerBar)
                    }
                }
            }
            // how the computer is during the show (on every page, also
            // locked): on the battery in show mode, until the charger is
            // plugged in again (outside show mode a message says it once)
            StatusBanner {
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: Core.settings.showMode && Core.power.onBattery
                level: "danger"
                text: window.batteryText()
            }
            // Windows may suspend the USB ports: said at each start, until hidden
            StatusBanner {
                id: usbNoticeBar
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: Core.power.usbSelectiveSuspend && !window.usbNoticeHidden
                level: "info"
                dismissible: true
                text: qsTr("Windows may suspend the USB ports (USB selective suspend): the DMX interface may stop")
                onDismissed: window.usbNoticeHidden = true
                onClosedByHand: window.barClosedByHand(usbNoticeBar)
                AppButton {
                    text: qsTr("How to turn it off")
                    implicitHeight: 28
                    // (its section of the manual: <a id="usb-selective-suspend"></a>)
                    onClicked: helpPanel.show("opciones#usb-selective-suspend")
                }
            }

            // learn mode: what to do next
            Rectangle {
                id: learnBar
                Layout.fillWidth: true
                Layout.preferredHeight: 38
                visible: Core.mapping.learnMode && !window.locked
                color: Qt.alpha(Theme.learn, 0.18)
                Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.learn }

                RowLayout {
                    anchors { fill: parent; leftMargin: 14; rightMargin: 8 }
                    spacing: 10
                    IconLabel { icon: Theme.iconTarget; color: Theme.learnText }
                    Text {
                        Layout.fillWidth: true
                        readonly property var pending: Core.mapping.pendingTarget
                        text: pending.target === undefined
                              ? qsTr("Learn mode: click a purple control (Shift+click still uses it)")
                              : qsTr("Move a control of your device or press a key for: %1  ·  Esc cancels").arg(Core.mapping.describeTarget(pending))
                        color: Theme.text
                        font.weight: pending.target === undefined ? Font.Normal : Font.DemiBold
                        elide: Text.ElideRight
                    }
                    // (the music always moves: its band is chosen here)
                    Text {
                        visible: Core.mapping.pendingTarget.target !== undefined
                        text: qsTr("Or with the music:")
                        color: Theme.textDim
                    }
                    Repeater {
                        model: Core.mapping.pendingTarget.target !== undefined ? Core.music.bands.map(b => b.name) : []
                        AppButton {
                            required property int index
                            required property string modelData
                            text: modelData
                            implicitHeight: 28
                            onClicked: Core.mapping.learnMusic(index)
                        }
                    }
                    AppButton {
                        text: qsTr("Mappings")
                        implicitHeight: 28
                        flat: true
                        onClicked: window.currentPage = window.pageMappings
                    }
                    AppButton {
                        text: qsTr("Done")
                        implicitHeight: 28
                        accentColor: Theme.learn
                        primary: true
                        onClicked: {
                            Core.mapping.learnMode = false
                            window.barClosedByHand(learnBar)
                        }
                    }
                }
                // (w10a) 500 ms without a click after it came or moved, as
                // the StatusBanners: the last one, over it
                BarGuard {
                    anchors.fill: parent
                    watched: parent
                }
            }

            // a new version on GitHub
            UpdateBanner {
                id: updateBanner
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                visible: wanted && !window.locked
                onInstallNow: window.installUpdate()
                onClosedByHand: window.barClosedByHand(updateBanner)
            }

            StackLayout {
                id: pageStack
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: window.locked ? window.pageShow
                              : window.currentPage === window.pagePlan ? window.pageProgram : window.currentPage
                // after the pages' own onVisibleChanged
                onCurrentIndexChanged: Qt.callLater(window.dropHiddenFocus)

                LivePage {
                    mixerView: window.showMixer
                    onEditScene: (id) => { Core.programmer.loadScene(id); window.currentPage = window.pageProgram }
                    onOpenScene: (id) => { scenesPage.select(id); window.currentPage = window.pageScenes }
                    onMessage: (text, isError) => window.showMessage(text, isError)
                }
                ShowPage {
                    id: showPage
                    locked: window.locked
                    editLocked: Core.settings.lockedScreens.indexOf("show") >= 0
                    fullScreen: window.visibility === Window.FullScreen
                    // the kiosk unlocks with the password, if there is one
                    onLockRequested: (lock) => { if (lock) window.locked = true; else lockDialog.openUnlock(() => window.locked = false) }
                    onFullScreenRequested: (enable) => window.setFullScreen(enable)
                    onOpenScene: (id) => { scenesPage.select(id); window.goTo(window.pageScenes) }
                    // (barra de pestañas · ola 3) «Fijar en la barra de pestañas»
                    onPinWanted: (id, pin) => window.hideTab("show:" + id, !pin)
                    onWindowWanted: window.openInWindow("show")
                    onMessage: (text, isError) => window.showMessage(text, isError)
                }
                ProgrammerPage {
                    id: programmerPage
                    // (on another page it stays as it was, and so do the groups
                    // isolated: no binding, which would pass by false on its way back)
                    Connections {
                        target: window
                        function onCurrentPageChanged() {
                            if (window.currentPage === window.pageProgram || window.currentPage === window.pagePlan)
                                programmerPage.planPage = window.currentPage === window.pagePlan
                        }
                    }
                    startFx: window.showFx
                    startPalettes: window.showPalettes
                    startFxImport: window.startFxImport
                    startKeypad: window.showKeypad
                    startRecord: window.showRecord
                    onMessage: (text, isError) => window.showMessage(text, isError)
                }
                ScenesPage {
                    id: scenesPage
                    onEditInProgrammer: (id) => { Core.programmer.loadScene(id); window.currentPage = window.pageProgram }
                    onOpenFx: { programmerPage.openFx(); window.currentPage = window.pageProgram }
                    onMessage: (text, isError) => window.showMessage(text, isError)
                }
                PatchPage {
                    id: patchPage
                    onMessage: (text, isError) => window.showMessage(text, isError)
                    onShowFixturesWanted: window.showShowFixtures()
                    // (Parte 2 · 6: «Revisar»)
                    onCheckWanted: window.toggleSetupCheck()
                }
                FixtureEditorPage { id: fixtureEditorPage; onMessage: (text, isError) => window.showMessage(text, isError) }
                OutputsPage { id: outputsPage; levelsView: window.showLevels; onCheckWanted: window.toggleSetupCheck() }
                MappingsPage {
                    id: mappingsPage
                    onMessage: (text, isError) => window.showMessage(text, isError)
                    onCheckWanted: window.toggleSetupCheck()
                }
                OptionsPage {
                    id: optionsPage
                    pageChoices: window.railRows.map(r => ({ id: r.id, text: r.text }))
                    onRailWanted: window.customizeRail()
                    onInstallUpdate: window.installUpdate()
                    onManualWanted: helpPanel.show("index")
                    onHelpWanted: (name) => helpPanel.show(name)
                    onGuideWanted: firstSteps.start()
                    onShowWanted: (path) => {
                        const url = Core.localFileUrl(path)
                        window.whenSaved(() => window.openShow(url), "open")
                    }
                    onShowFixturesWanted: window.showShowFixtures()
                    onCrashReportWanted: crashReportDialog.openChooser()
                }
                // (index pagePlaybacks)
                PlaybacksPage {
                    id: playbacksPage
                    onOpenScene: (id) => { scenesPage.select(id); window.goTo(window.pageScenes) }
                }
                // (barra de pestañas · ola 5; the last one: its index is pageMonitor)
                MonitorPage { id: monitorPage }
            }
        }
    }
    // (w10a) Over the pages, in their place under the bars: no press for
    // 500 ms once a bar was closed by hand (barClosedByHand). Below the
    // side panels, the dialogs, the menus and the toast (the overlay), never
    // over the bars or the top bar; the wheel, the pointer over the page and
    // a press begun before (a fader held) go on
    BarGuard {
        id: pageGuard
        x: pagesRow.x + barColumn.x + pageStack.x
        y: pagesRow.y + barColumn.y + pageStack.y
        width: pageStack.width
        height: pageStack.height
    }

    /* ****************************************************************
     * Dialogs
     * ****************************************************************/
    component ConfirmPopup: Popup {
        id: popupRoot
        property string heading: ""
        property string body: ""
        default property alias buttons: buttonRow.data

        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 460
        modal: true
        padding: 18
        closePolicy: Popup.NoAutoClose
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }
        contentItem: ColumnLayout {
            spacing: 12
            Text { text: popupRoot.heading; color: Theme.text; font.pixelSize: Theme.fontLarge; font.weight: Font.Bold }
            Text { Layout.fillWidth: true; text: popupRoot.body; color: Theme.textDim; wrapMode: Text.WordWrap }
            RowLayout {
                id: buttonRow
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
            }
        }
    }

    LockDialog { id: lockDialog }

    // (barra de pestañas · ola 1) «Personalizar la barra»: the rail behind it
    // changes at once; each change asks the password of the setup when it is
    // locked again meanwhile. It goes when the SHOW locks
    RailDialog {
        id: railDialog
        rows: window.railRows
        showRows: window.railShowRows
        changed: window.railCustomized
        onHideWanted: (id, off) => window.hideTab(id, off)
        onMoveWanted: (id, delta) => window.moveTab(id, delta)
        onResetWanted: window.resetRail()
        readonly property bool kiosk: window.locked
        onKioskChanged: if (kiosk) close()
    }

    // show mode: a button held before closing or opening another show
    HoldDialog { id: holdDialog }

    // the sounds, videos and pictures of the show that opened and aren't there
    // (a locked SHOW, a kiosk, only says it)
    MissingFilesDialog {
        id: missingFiles
        function notify() {
            if (window.locked)
                window.showMessage(qsTr("%n file(s) of the show are missing", "", Core.missingFiles.length), true)
            else if (!opened)
                open()
        }
        onMessage: (text, isError) => window.showMessage(text, isError)
        // (w2fix: the messages that waited for the start's dialogs)
        onClosed: window.releaseToasts()
    }
    Connections {
        target: Core
        function onMissingFilesChanged() {
            if (Core.missingFiles.length > 0)
                missingFiles.notify()
        }
    }

    // «Fixtures of this show» (Parte 2 · 1): never by itself; from the chip
    // of the Patch, Options › Fixture library, and the rows of the check of
    // the setup (showShowFixtures())
    ShowFixturesDialog {
        id: showFixturesDialog
        onMessage: (text, isError) => window.showMessage(text, isError)
    }
    /** Open «Fixtures of this show» (the Patch, Options; the check of the setup) */
    function showShowFixtures() {
        if (!showFixturesDialog.opened)
            showFixturesDialog.open()
    }

    ConfirmPopup {
        id: closeDialog
        /** What replaces the show afterwards (New, Open...); null: closing */
        property var then: null
        function proceed() {
            const action = then
            then = null
            if (action) {
                action()
            } else {
                window.closeConfirmed = true
                window.close()
            }
        }
        heading: qsTr("Save changes?")
        body: qsTr("“%1” has unsaved changes.").arg(Core.showTitle)
        AppButton { text: qsTr("Cancel"); onClicked: { closeDialog.then = null; closeDialog.close() } }
        AppButton {
            text: qsTr("Don't save")
            onClicked: { closeDialog.close(); closeDialog.proceed() }
        }
        AppButton {
            text: qsTr("Save")
            primary: true
            onClicked: {
                closeDialog.close()
                window.saveOrAsk(() => closeDialog.proceed())
            }
        }
    }

    // «Back to this version» (Parte 2 · 3a): a Save over its show, whose file
    // becomes a version first (also with the versions off). Nothing that
    // plays changes. Esc stays Stop all (it never closes it)
    ConfirmPopup {
        id: restoreDialog
        heading: qsTr("Back to this version?")
        // (w3fix: its show gone since it opened, nothing is kept: it is
        // written there as a new file. Looked for when the bar's button is
        // clicked)
        body: Core.versionOriginExists
              ? qsTr("“%1” becomes this version %2. The show it had is kept in «Previous versions».")
                .arg(window.versionShowName()).arg(window.versionWhen(Core.versionTime))
              : qsTr("“%1” is no longer in its folder: this version %2 is saved there with its name.")
                .arg(window.versionShowName()).arg(window.versionWhen(Core.versionTime))
        AppButton { text: qsTr("Cancel"); onClicked: restoreDialog.close() }
        AppButton {
            text: qsTr("Back to this version")
            primary: true
            onClicked: {
                restoreDialog.close()
                const name = window.versionShowName()
                window.runSave(() => Core.restoreVersion(), null,
                               Core.versionOriginExists
                               ? qsTr("“%1” is this version again · the show it had is in «Previous versions»").arg(name)
                               : qsTr("“%1” is this version again").arg(name))
            }
        }
    }

    // A Save over a file a newer DMX Total Control saved with parts this one
    // doesn't know (Parte 2 · 3a: asked once per file and session, from every
    // Save: Ctrl+S, the button, «Save changes?», Save as, «Back to this
    // version»). Another name is the first answer; «Save over it» keeps the
    // file it replaces as a version, and does the same Save again
    ConfirmPopup {
        id: overwriteDialog
        /** The Save that asked, what came after it and its message */
        property var attempt: null
        property var then: null
        property string done: ""
        /** Core.saveConfirmation when it asked */
        property var confirmation: ({})
        function ask(attempt, then, done) {
            overwriteDialog.attempt = attempt
            overwriteDialog.then = then || null
            overwriteDialog.done = done || ""
            overwriteDialog.confirmation = Core.saveConfirmation
            open()
        }
        function forget() {
            attempt = null
            then = null
            done = ""
        }
        width: 560
        heading: qsTr("Save over “%1”?").arg(confirmation.name || "")
        // (w3fix: a Creator without its version: said without it)
        body: (confirmation.version || "").length === 0
              ? (confirmation.safety
                 ? qsTr("It was saved with a newer version of DMX Total Control. This version doesn't know all its parts, its safety settings among them: saving over it drops them. The show there now is kept in «Previous versions».")
                 : qsTr("It was saved with a newer version of DMX Total Control. This version doesn't know all its parts: saving over it drops them. The show there now is kept in «Previous versions»."))
              : (confirmation.safety
                 ? qsTr("It was saved with DMX Total Control %1. This version doesn't know all its parts, its safety settings among them: saving over it drops them. The show there now is kept in «Previous versions».")
                 : qsTr("It was saved with DMX Total Control %1. This version doesn't know all its parts: saving over it drops them. The show there now is kept in «Previous versions»."))
                .arg(confirmation.version)
        AppButton { text: qsTr("Cancel"); onClicked: { overwriteDialog.close(); overwriteDialog.forget() } }
        AppButton {
            text: qsTr("Save over it")
            onClicked: {
                const attempt = overwriteDialog.attempt
                const then = overwriteDialog.then
                const done = overwriteDialog.done
                overwriteDialog.close()
                overwriteDialog.forget()
                Core.confirmOverwrite(overwriteDialog.confirmation.url)
                if (attempt)
                    window.runSave(attempt, then, done)
            }
        }
        AppButton {
            text: qsTr("Save with another name…")
            primary: true
            onClicked: {
                const then = overwriteDialog.then
                overwriteDialog.close()
                overwriteDialog.forget()
                window.saveAs(then, overwriteDialog.confirmation.proposed)
            }
        }
    }

    // the start after a session that didn't end cleanly (Parte 2 · 2): «El
    // programa se cerró de golpe», the copy, a show that closed it while it
    // opened; then the problems of the show, as after the copy
    CrashDialog {
        id: crashDialog
        locked: window.locked
        onMessage: (text, isError) => window.showMessage(text, isError)
        onReportWanted: (log) => crashReportDialog.openFor(log)
        // (w2fix: the problems of the show, then the messages that waited;
        // with the missing files open, once it is closed)
        onFinished: {
            window.tellOpenProblems()
            if (!missingFiles.opened)
                window.releaseToasts()
        }
        // (w2fix: «Volver» replaces the show open, which has changes)
        onSaveWanted: window.whenSaved(() => crashDialog.resumeAnswered(), "open")
    }
    // «Contar el fallo»: the text for GitHub (nothing is sent)
    CrashReportDialog {
        id: crashReportDialog
        onMessage: (text, isError) => window.showMessage(text, isError)
    }
    // a copy kept aside (Open ▾ › Recovery copies): opened as an untitled
    // show, once the changes of the one open are saved or left
    RecoveryCopyDialog {
        id: recoveryCopyDialog
        onMessage: (text, isError) => window.showMessage(text, isError)
        onOpenWanted: (file) => window.whenSaved(() => {
            const title = recoveryCopyDialog.copy.title || ""
            if (Core.startup.openAsideCopyUntitled(file))
                window.showMessage(qsTr("Recovery copy of “%1” opened as an untitled show: save it with Save as").arg(title))
            else
                window.showMessage(Core.lastError.length > 0 ? Core.lastError : qsTr("The recovery copy could not be opened"), true)
        }, "open")
    }

    ConfirmPopup {
        id: recoveryDialog
        heading: qsTr("Recover the unsaved show?")
        body: qsTr("The application didn't close properly last time. There is a recovery copy of “%1” from %2, with the changes that weren't saved.")
              .arg(Core.recoveryShow).arg(Core.recoveryTime)
        AppButton {
            text: qsTr("Discard")
            onClicked: {
                Core.discardRecovery()
                recoveryDialog.close()
                window.tellOpenProblems()
                // (w2fix: the messages that waited for the answer)
                if (!missingFiles.opened)
                    window.releaseToasts()
            }
        }
        AppButton {
            text: qsTr("Recover")
            primary: true
            onClicked: {
                recoveryDialog.close()
                if (Core.recoverShow())
                    window.showMessage(qsTr("Show recovered. Remember to save it."))
                else
                    window.showMessage(Core.lastError, true)
                window.releaseToasts()
            }
        }
    }

    /* ****************************************************************
     * Toast notifications
     * ****************************************************************/

    // the manual (F12, «?») and the first steps guide (first start, Options)
    // below the top bar: blackout and stop all stay at hand
    HelpPanel {
        id: helpPanel
        objectName: "helpPanel"
        y: window.header ? window.header.height : 0
        height: window.height - y
        // (Parte 2 · 6: never with the panel of the check)
        onAboutToShow: setupCheckPanel.close()
        // (w6fix: its × is over the × of the top bar: barsGuarded())
        onAboutToHide: window.sidePanelClosedAt = Date.now()
    }
    // «Revisión del montaje» (Parte 2 · 6), beside the page, under the top
    // bar as the manual (never with it): the page stays usable. It never
    // takes the keyboard focus and Esc never closes it (Esc stays Stop all)
    SetupCheckPanel {
        id: setupCheckPanel
        y: window.header ? window.header.height : 0
        height: window.height - y
        setupLocked: window.setupLocked
        onAboutToShow: helpPanel.close()
        // (w6fix: its × is over the × of the top bar, and the drawer lets a
        // click through while it slides out: the time of the close asked,
        // never of its end, onClosed. barsGuarded())
        onAboutToHide: window.sidePanelClosedAt = Date.now()
        onActionWanted: (problem, action, value) => window.runProblemAction(problem, action, value)
        onMessage: (text, isError) => window.showMessage(text, isError)
    }
    // GDTF-Share for the rows of the check (made the first time it is asked).
    // (w6fix: on the saved list: opening it asks GDTF-Share nothing, only
    // «Comprobar ahora» and the buttons of the window itself do)
    Loader {
        id: checkShareLoader
        active: false
        sourceComponent: Component { GdtfShareDialog { savedListOnOpen: true } }
    }
    FirstStepsGuide {
        id: firstSteps
        pagePatch: window.pagePatch
        pageProgram: window.pageProgram
        pageLive: window.pageLive
        pagePlaybacks: window.pagePlaybacks
        onPageWanted: (page) => window.goTo(page)
        onPracticeWanted: (url) => window.whenSaved(() => window.openShow(url), "open")
        onManualWanted: helpPanel.show("primeros-pasos")
    }

    // The toast (showMessage), above the pages and the dialogs. It never
    // takes a click but on its × (the faders and buttons under it stay at
    // hand: the Flash buttons of the SHOW in a kiosk), nor the keyboard
    // (Esc stays Stop all)
    Rectangle {
        id: toast

        property string text: ""
        property bool isError: false
        // (Parte 2 · 3a, w3fix: a warning, its own colour: the show is saved)
        property bool isWarning: false
        readonly property color textColor: isError ? Theme.textOn(Theme.fill(Theme.danger))
                                         : isWarning ? Theme.textOn(Theme.fill(Theme.warning)) : Theme.text

        parent: Overlay.overlay
        z: 1000
        visible: false
        x: (window.width - width) / 2
        // (where the toast always was: 90 px above the bottom of the pages,
        // under the header; the overlay starts at the top of the window)
        y: window.height - height - 90 + (window.header ? window.header.height : 0)
        // a long message (a path) wraps inside the window
        width: Math.min(toastText.implicitWidth + 12 + 8 + toastClose.width + 8, window.width - 64)
        height: Math.max(toastText.height, toastClose.height) + 24
        radius: Theme.radius
        color: isError ? Theme.fill(Theme.danger) : isWarning ? Theme.fill(Theme.warning) : Theme.surfaceRaised
        border.color: isError ? Qt.darker(Theme.danger, 1.3) : isWarning ? Qt.darker(Theme.warning, 1.3) : Theme.borderStrong

        Text {
            id: toastText
            anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
            width: toast.width - 12 - 8 - toastClose.width - 8
            text: toast.text
            color: toast.textColor
            font.pixelSize: Theme.fontNormal
            wrapMode: Text.Wrap
        }
        // its × (an error stays longer: it covers what is below)
        Rectangle {
            id: toastClose
            anchors { right: parent.right; rightMargin: 8; top: parent.top; topMargin: 12 }
            width: 22
            height: 22
            radius: 11
            color: toastCloseArea.containsMouse ? Qt.alpha(toast.textColor, 0.16) : "transparent"
            IconLabel { anchors.centerIn: parent; icon: Theme.iconClose; size: 11; color: toast.textColor }
            MouseArea {
                id: toastCloseArea
                anchors { fill: parent; margins: -5 }
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: window.closeToast()
            }
        }

        Timer {
            id: toastTimer
            onTriggered: {
                ToastQueue.tick(window.toastQueue, Date.now())
                window.updateToast()
            }
        }
    }
}
