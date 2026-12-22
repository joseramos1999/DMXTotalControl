/*
  DMX Total Control
  SecondWindow.qml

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
 * «Abrir en otra ventana»: a live page (the SHOW, Directo, the playbacks,
 * Monitor or the plan as it sounds) in a window of its own, for another
 * screen, while the main one goes on with something else. It plays, it
 * doesn't edit. Its Stop all and Blackout are the ones of the program. Where
 * it is, what it shows and whether it is open are kept on this computer
 * (Core.settings.secondWindow): it comes back at the next start.
 */
ThemedWindow {
    id: second

    /** The live pages of the program ({ id, text, icon }: rows of pageTable) */
    property var pages: []
    readonly property var views: pages.concat([{ id: "plan", text: qsTr("Stage plan"), icon: Theme.iconLight }])
    /** What it shows: "show", "live", "playbacks", "monitor" or "plan" */
    property string view: "show"
    /** The ID of the page of the SHOW in it */
    property string showPageId: ""
    /** The kiosk: only the SHOW plays here too (Monitor and the plan, only to
     *  look at, stay); no other view is chosen, nor is the window closed */
    property bool locked: false
    readonly property string shownView: locked && (view === "live" || view === "playbacks") ? "show" : view
    readonly property bool fullScreen: visibility === Window.FullScreen

    /** Open the scene $id in Scenes ($edit: in Program), in the main window */
    signal sceneWanted(int id, bool edit)

    title: (views.find(v => v.id === shownView) || { text: "" }).text + " — " + Core.showTitle + " — " + Core.appName
           + (Core.testCopy ? " " + qsTr("(test)") : "")
    transientParent: null
    minimumWidth: 640
    minimumHeight: 420

    /** $what on it, the SHOW on the page $page (an ID; "": the one it had),
     *  where it was the last time. $quiet: the keyboard stays where it is */
    function openOn(what, page, quiet) {
        view = views.some(v => v.id === what) ? what : "show"
        if (page.length > 0) {
            showPageId = page
            if (shownView === "show" && content.item)
                content.item.currentPage = Math.max(0, Core.surface.pageIndex(page))
        }
        used = true
        if (!visible)
            place()
        else if (visibility === Window.Minimized)
            visibility = shownAs
        if (!quiet) {
            raise()
            requestActivate()
        }
    }
    /** On the screen it was on, the first time on one without the main window
     *  ($home: at() of its screen). A screen that isn't there any more: a
     *  normal window */
    property string home: ""
    function at(s) { return [s.name, s.virtualX, s.virtualY].join() }
    function place() {
        const was = Core.settings.secondWindow
        const all = Application.screens
        const same = all.find(s => s.name === was.screen && s.virtualX === was.screenX && s.virtualY === was.screenY)
                  || all.find(s => s.name === was.screen)
        const to = same || all.find(s => at(s) !== home) || all[0]
        screen = to
        const again = was.width > 0
        width = Math.max(minimumWidth, Math.min(again ? was.width : Math.round(to.width * 0.8), to.width))
        height = Math.max(minimumHeight, Math.min(again ? was.height : Math.round(to.height * 0.8), to.height))
        x = to.virtualX + Math.max(0, Math.min(again ? was.x : Math.round((to.width - width) / 2), to.width - width))
        // (its title bar in sight)
        y = to.virtualY + Math.max(30, Math.min(again ? was.y : Math.round((to.height - height) / 2), to.height - height))
        visibility = same && (was.state === Window.FullScreen || was.state === Window.Maximized) ? was.state : Window.Windowed
    }

    /** As it is when it isn't minimized */
    property int shownAs: Window.Windowed
    onVisibilityChanged: if (visibility !== Window.Minimized && visibility !== Window.Hidden) shownAs = visibility

    // kept a moment after its last change (never opened: as it was)
    property bool used: false
    readonly property string now: [visible, view, showPageId, visibility, x, y, width, height].join()
    onNowChanged: if (used && !leaving) keeper.restart()
    Timer { id: keeper; interval: 400; onTriggered: second.keep() }
    property bool leaving: false
    function keep() {
        keeper.stop()
        const was = Core.settings.secondWindow
        const kept = Object.assign({}, was, { open: visible, view: view, page: showPageId })
        // (its screen isn't connected and it waits on the one of the main
        // window: it goes back there, as it was)
        const away = !!was.screen && at(Screen) === home && !Application.screens.some(s => s.name === was.screen)
        if (visible && !away) {
            Object.assign(kept, { screen: Screen.name, screenX: Screen.virtualX, screenY: Screen.virtualY, state: shownAs })
            // (full screen or maximized: the size to come back to stays)
            if (visibility === Window.Windowed)
                Object.assign(kept, { x: x - Screen.virtualX, y: y - Screen.virtualY, width: width, height: height })
        }
        Core.settings.secondWindow = kept
    }
    /** The program closes: this one with it, to come back as it is */
    function leave() {
        if (visible || keeper.running)
            keep()
        leaving = true
        close()
    }
    onVisibleChanged: content.load()
    onShownViewChanged: content.load()
    onClosing: (close) => {
        if (locked && !leaving)
            close.accepted = false
    }
    function setFullScreen(on) { visibility = on ? Window.FullScreen : Window.Windowed }

    /** Esc in this window: true when it only disarmed Record of its playbacks */
    function takeEsc() {
        if (shownView !== "playbacks" || !content.item || !content.item.recordArmed)
            return false
        content.item.recordArmed = false
        return true
    }

    // the keys of the live pages, as in the main window (Esc is there, for both)
    readonly property bool textFocus: activeFocusItem !== null && activeFocusItem.cursorPosition !== undefined
    readonly property bool playbackKeys: shownView === "playbacks" && !textFocus
    Shortcut { sequence: "F11"; onActivated: second.setFullScreen(!second.fullScreen) }
    Shortcut { sequence: "Ctrl+B"; onActivated: Core.blackout = !Core.blackout }
    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: (second.shownView === "show" || second.shownView === "live") && Core.recall.available && !second.textFocus
        onActivated: Core.liveResume.recallOrResume()
    }
    Shortcut { sequence: "Space"; enabled: second.playbackKeys; autoRepeat: false; onActivated: Core.playbacks.mainGo() }
    Shortcut { sequence: "Shift+Space"; enabled: second.playbackKeys; autoRepeat: false; onActivated: Core.playbacks.mainBack() }
    Shortcut { sequence: "PgUp"; enabled: second.playbackKeys; onActivated: Core.playbacks.previousPage() }
    Shortcut { sequence: "PgDown"; enabled: second.playbackKeys; onActivated: Core.playbacks.nextPage() }
    Shortcut { sequence: "G"; enabled: second.shownView !== "show"; onActivated: Core.drive.beatGo() }
    Shortcut { sequence: "Ctrl+Right"; onActivated: Core.zones.nextAll() }
    Shortcut { sequence: "Ctrl+Left"; onActivated: Core.zones.previousAll() }

    Component {
        id: showView
        ShowPage {
            apart: true
            editLocked: true
            locked: second.locked
            Component.onCompleted: {
                follow()
                takeKeys()
            }
            /** The same page while the pages are moved or deleted in the main window */
            function follow() {
                const k = Core.surface.pageIndex(second.showPageId)
                if (k >= 0)
                    currentPage = k
                else
                    second.showPageId = Core.surface.pageId(currentPage)
            }
            onPagesChanged: follow()
            onCurrentPageChanged: second.showPageId = Core.surface.pageId(currentPage)
            onOpenScene: (id) => second.sceneWanted(id, false)
        }
    }
    Component {
        id: liveView
        LivePage {
            onEditScene: (id) => second.sceneWanted(id, true)
            onOpenScene: (id) => second.sceneWanted(id, false)
        }
    }
    Component {
        id: playbacksView
        PlaybacksPage {
            Component.onCompleted: forceActiveFocus()
            onOpenScene: (id) => second.sceneWanted(id, false)
        }
    }
    Component { id: monitorView; MonitorPage { } }
    Component {
        id: planView
        Item {
            StagePlan {
                anchors { fill: parent; margins: 16 }
                fixtures: Core.patch.fixtures
                live: true
                labels: Core.settings.planLabelsPatch
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 50
            color: Theme.surface

            RowLayout {
                anchors { fill: parent; leftMargin: 12; rightMargin: 12 }
                spacing: 6

                Repeater {
                    model: second.locked ? [] : second.views
                    delegate: AppButton {
                        required property var modelData
                        readonly property bool narrow: second.width < 1000
                        objectName: "view-" + modelData.id
                        text: narrow ? "" : modelData.text
                        iconGlyph: modelData.icon
                        highlighted: second.shownView === modelData.id
                        onClicked: second.view = modelData.id
                        ToolTip.text: modelData.text
                        ToolTip.visible: hovered && narrow
                    }
                }
                Item { Layout.fillWidth: true }
                AppButton {
                    objectName: "secondBlackout"
                    text: qsTr("Blackout")
                    iconGlyph: Theme.iconPower
                    highlighted: Core.blackout
                    accentColor: Theme.danger
                    onClicked: Core.blackout = !Core.blackout
                    ToolTip.text: "Ctrl+B"
                    ToolTip.visible: hovered
                }
                AppButton {
                    objectName: "secondStop"
                    text: qsTr("Stop all")
                    iconGlyph: Theme.iconStop
                    accentColor: Theme.danger
                    primary: true
                    onClicked: Core.stopAll()
                    ToolTip.text: "Esc"
                    ToolTip.visible: hovered
                }
                AppButton {
                    iconGlyph: second.fullScreen ? Theme.iconCompress : Theme.iconExpand
                    onClicked: second.setFullScreen(!second.fullScreen)
                    ToolTip.text: (second.fullScreen ? qsTr("Exit full screen") : qsTr("Full screen")) + " (F11)"
                    ToolTip.visible: hovered
                }
            }
        }

        // (only while it is open)
        Loader {
            id: content
            objectName: "secondContent"
            Layout.fillWidth: true
            Layout.fillHeight: true
            /** (hidden before it goes: a page lets go of what it holds down
             *  when it is hidden, never when it is destroyed) */
            function load() {
                if (item)
                    item.visible = false
                sourceComponent = second.visible ? ({ show: showView, live: liveView, playbacks: playbacksView,
                                                      monitor: monitorView, plan: planView })[second.shownView] : null
            }
        }
    }
}
