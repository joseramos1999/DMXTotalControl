/*
  DMX Total Control
  HealthPopup.qml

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
 * Parte 2 · 5: «Estado del directo», under the health pilot of the top bar
 * (Core.health): what is wrong now, each with the way to where it is fixed
 * (Outputs, Mappings, Options; the processor, the frames, the battery and
 * the output that stands still have no page: their detail is the advice),
 * what it watches while all is well, and the last problems of the session.
 * Opening it marks the problems seen (the pad stops blinking).
 *
 * It is opened when something is wrong, which is when the hand may go to
 * Esc: it never takes the keyboard and Esc never closes it alone (Esc stays
 * Stop all; Main closes it in that same press). A press outside it closes
 * it. With the SHOW locked (the kiosk) the list is the same, and its buttons
 * unlock first, held a second as the lock button of the SHOW.
 */
Popup {
    id: popup

    /** The SHOW locked (the kiosk): «Unlock and open …», held a second */
    property bool locked: false
    /** When it last closed (the press on the pilot that closed it doesn't
     *  open it again) */
    property double closedAt: 0
    /** A row's button: where its problem is fixed (Main: window.showProblem,
     *  the kiosk unlocked first) */
    signal problemWanted(var problem)

    width: 460
    padding: 14
    // (inside the window, under the pilot)
    margins: 8
    modal: false
    focus: false
    // (never on Esc: it stays Stop all)
    closePolicy: Popup.CloseOnPressOutside
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    onAboutToShow: {
        now = Date.now()
        Core.health.markSeen()
    }
    onAboutToHide: closedAt = Date.now()

    /** The clock of «since 22:41 (3 min)», while it shows */
    property double now: Date.now()
    Timer {
        interval: 20000
        repeat: true
        running: popup.visible
        onTriggered: popup.now = Date.now()
    }

    readonly property var problems: Core.health.problems
    /** (w5fix) The rows of «Now», one per problem by its key, kept in place
     *  when only their words change (a timing or CPU detail every second
     *  or two): a row's held «Unlock and open …» or a click on its button
     *  never starts again. Each row reads its problem in byKey */
    property var byKey: ({})
    ListModel { id: rows }
    function syncRows() {
        const list = Core.health.problems
        const map = {}
        for (const p of list)
            map[p.key] = p
        // (first: a new row reads its problem at once)
        popup.byKey = map
        for (let i = rows.count - 1; i >= 0; i--) {
            if (map[rows.get(i).key] === undefined)
                rows.remove(i)
        }
        for (let i = 0; i < list.length; i++) {
            let at = -1
            for (let j = i; j < rows.count; j++) {
                if (rows.get(j).key === list[i].key) {
                    at = j
                    break
                }
            }
            if (at < 0)
                rows.insert(i, { key: list[i].key })
            else if (at !== i)
                rows.move(at, i, 1)
        }
    }
    Connections {
        target: Core.health
        function onChanged() { popup.syncRows() }
    }
    Component.onCompleted: syncRows()
    readonly property int errors: problems.filter(p => p.level === "error").length
    readonly property int warnings: problems.length - errors
    /** The last ten lines of the history, the newest first */
    readonly property var lastProblems: Core.health.history.slice(0, 10)

    /** The colour of the text of a level, on the popup (its own colour,
     *  towards the text where it doesn't read: red stays red) */
    function tone(level) {
        return Theme.readable(level === "error" ? Theme.danger : Theme.warning, Theme.surface)
    }
    /** «3 min», «1 h 5 min»: "" under a minute */
    function minutesText(ms) {
        const minutes = Math.floor(ms / 60000)
        if (minutes < 1)
            return ""
        if (minutes < 60)
            return qsTr("%1 min").arg(minutes)
        return qsTr("%1 h %2 min").arg(Math.floor(minutes / 60)).arg(minutes % 60)
    }
    /** How long a line of the history lasted: «35 s», «4 min» */
    function durationText(ms) {
        if (ms < 60000)
            return qsTr("%1 s").arg(Math.max(1, Math.round(ms / 1000)))
        return minutesText(ms)
    }
    /** «since 22:41 (3 min)» (· missing since the show opened) */
    function sinceText(problem) {
        const lasted = problem.sinceMs > 0 ? minutesText(popup.now - problem.sinceMs) : ""
        let text = lasted.length > 0 ? qsTr("since %1 (%2)").arg(problem.since).arg(lasted)
                                     : qsTr("since %1").arg(problem.since)
        if (problem.sinceOpen)
            text += " · " + qsTr("missing when the show opened")
        return text
    }
    /** The button of a problem: the page where it is fixed ("": none) */
    function buttonText(problem) {
        const page = problem.target && problem.target.page ? problem.target.page : ""
        switch (page) {
        case "outputs": return popup.locked ? qsTr("Unlock and open Outputs") : qsTr("Open Outputs")
        case "mappings": return popup.locked ? qsTr("Unlock and open Mappings") : qsTr("Open Mappings")
        case "options": return popup.locked ? qsTr("Unlock and open Options") : qsTr("Open Options")
        }
        return ""
    }
    /** A line of the history: «22:31 · APC mini mk2 disconnected · 35 s» */
    function historyText(line) {
        return line.start + "  ·  " + line.text + "  ·  "
               + (line.running ? qsTr("still on") : popup.durationText(line.durationMs))
    }
    /** «a, b and c» */
    function joinList(parts) {
        if (parts.length <= 1)
            return parts.join("")
        return qsTr("%1 and %2").arg(parts.slice(0, -1).join(", ")).arg(parts[parts.length - 1])
    }
    /** What it watches ($long: with the names and the numbers) */
    function watchingParts(long) {
        const w = Core.health.watching
        const parts = []
        const universes = w.universes || 0
        if (universes > 0)
            parts.push(qsTr("%n universe(s) with their interface", "", universes))
        const controllers = w.controllers || []
        if (controllers.length > 0)
            parts.push(long ? qsTr("%n controller(s) (%1)", "", controllers.length).arg(controllers.join(", "))
                            : qsTr("%n controller(s)", "", controllers.length))
        const networks = w.networks || []
        if (networks.length > 0)
            parts.push(long ? qsTr("%n network(s) (%1)", "", networks.length).arg(networks.join(", "))
                            : qsTr("%n network(s)", "", networks.length))
        if (!long || w.cpu === undefined || w.cpu < 0)
            parts.push(qsTr("the CPU"))
        else if (w.systemCpu !== undefined && w.systemCpu >= 0)
            parts.push(qsTr("the CPU (%1 % · computer %2 %)").arg(w.cpu).arg(w.systemCpu))
        else
            parts.push(qsTr("the CPU (%1 %)").arg(w.cpu))
        if (!long)
            parts.push(qsTr("the frames"))
        else if ((w.lost || 0) === 0)
            parts.push(qsTr("the frames (none late in the last minute)"))
        else
            parts.push(qsTr("the frames (%n late in the last minute)", "", w.lost))
        return parts
    }
    /** «Watching: 3 universes with their interface, … and the frames.
     *  Autosave: 22:40.» */
    function watchingText() {
        let text = qsTr("Watching: %1.").arg(joinList(watchingParts(true)))
        const autosave = Core.health.watching.autosave || ""
        if (autosave.length > 0)
            text += " " + qsTr("Autosave: %1.").arg(autosave)
        return text
    }
    /** The tooltip of the pilot: a line per problem, or what it watches */
    function tipText() {
        if (problems.length === 0)
            return qsTr("All in order · watching %1").arg(joinList(watchingParts(false)))
        return problems.map(p => qsTr("%1 · since %2").arg(p.text).arg(p.since)).join("\n")
    }

    component Heading: Text {
        Layout.fillWidth: true
        color: Theme.textDim
        font.pixelSize: Theme.fontSmall
        font.weight: Font.Bold
        elide: Text.ElideRight
    }

    contentItem: ColumnLayout {
        spacing: 8

        // the heading: what it is, and a chip with how many of each
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            IconLabel {
                icon: Theme.iconHeartPulse
                size: 15
                color: popup.errors > 0 ? popup.tone("error") : popup.warnings > 0 ? popup.tone("warning")
                                        : Theme.readable(Theme.success, Theme.surface)
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Live health")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
                elide: Text.ElideRight
            }
            Rectangle {
                readonly property color tint: popup.errors > 0 ? Theme.danger : popup.warnings > 0 ? Theme.warning : Theme.success
                implicitWidth: chipText.implicitWidth + 18
                implicitHeight: 24
                radius: 12
                color: Qt.alpha(tint, 0.16)
                border.color: Qt.alpha(tint, 0.6)
                Text {
                    id: chipText
                    anchors.centerIn: parent
                    text: popup.errors > 0 && popup.warnings > 0
                          ? qsTr("%1, %2").arg(qsTr("%n error(s)", "", popup.errors)).arg(qsTr("%n warning(s)", "", popup.warnings))
                          : popup.errors > 0 ? qsTr("%n error(s)", "", popup.errors)
                          : popup.warnings > 0 ? qsTr("%n warning(s)", "", popup.warnings)
                          : qsTr("All in order")
                    color: Theme.text
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.DemiBold
                }
            }
        }

        // nothing wrong: what is watched (it makes the green dot believable)
        ColumnLayout {
            Layout.fillWidth: true
            visible: popup.problems.length === 0
            spacing: 4
            Text {
                Layout.fillWidth: true
                text: qsTr("All in order.")
                color: Theme.readableOn(Theme.success, Theme.surface)
                font.weight: Font.Bold
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                text: popup.watchingText()
                color: Theme.textDim
                wrapMode: Text.WordWrap
            }
        }

        // now: errors first, the newest first
        Heading {
            visible: popup.problems.length > 0
            text: qsTr("Now")
        }
        Flickable {
            id: nowFlick
            Layout.fillWidth: true
            visible: popup.problems.length > 0
            Layout.preferredHeight: Math.min(nowList.implicitHeight, 340)
            contentHeight: nowList.implicitHeight
            clip: true
            interactive: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { visible: nowFlick.interactive }

            ColumnLayout {
                id: nowList
                width: nowFlick.width
                spacing: 6
                Repeater {
                    model: rows
                    delegate: Rectangle {
                        id: problemRow
                        required property string key
                        // (its problem now: the row stays, its words follow)
                        readonly property var modelData: popup.byKey[key] || ({})
                        readonly property color tint: modelData.level === "error" ? Theme.danger : Theme.warning
                        readonly property string action: popup.buttonText(modelData)
                        Layout.fillWidth: true
                        implicitHeight: rowContent.implicitHeight + 16
                        radius: Theme.radiusSmall
                        color: Qt.alpha(tint, 0.10)
                        border.color: Qt.alpha(tint, 0.55)

                        RowLayout {
                            id: rowContent
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 8; leftMargin: 10 }
                            spacing: 10
                            IconLabel {
                                Layout.alignment: Qt.AlignTop
                                Layout.topMargin: 2
                                icon: Theme.iconWarning
                                size: 13
                                color: popup.tone(problemRow.modelData.level)
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    Layout.fillWidth: true
                                    text: problemRow.modelData.text || ""
                                    color: Theme.text
                                    font.weight: Font.Bold
                                    wrapMode: Text.WordWrap
                                }
                                Text {
                                    Layout.fillWidth: true
                                    visible: (problemRow.modelData.detail || "").length > 0
                                    text: problemRow.modelData.detail || ""
                                    color: Theme.textDim
                                    font.pixelSize: Theme.fontSmall
                                    wrapMode: Text.WordWrap
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: popup.sinceText(problemRow.modelData)
                                    color: Theme.textFaint
                                    font.pixelSize: Theme.fontSmall
                                    wrapMode: Text.WordWrap
                                }
                                // where it is fixed (the kiosk: held a second,
                                // one unlock, then there)
                                AppButton {
                                    Layout.topMargin: 4
                                    visible: problemRow.action.length > 0 && !popup.locked
                                    text: problemRow.action
                                    iconGlyph: Theme.iconChevronRight
                                    implicitHeight: 28
                                    onClicked: popup.problemWanted(problemRow.modelData)
                                }
                                HoldButton {
                                    Layout.topMargin: 4
                                    visible: problemRow.action.length > 0 && popup.locked
                                    text: problemRow.action
                                    iconGlyph: Theme.iconUnlock
                                    implicitHeight: 28
                                    holdMs: 1000
                                    // (never the keyboard: Esc stays Stop all)
                                    focusPolicy: Qt.NoFocus
                                    accentColor: Theme.warning
                                    onHeld: popup.problemWanted(problemRow.modelData)
                                    ToolTip.text: qsTr("Hold a second to unlock")
                                    ToolTip.visible: hovered && !holding
                                    ToolTip.delay: 300
                                }
                            }
                        }
                    }
                }
            }
        }

        // the last problems of the session (kept across shows), newest first
        Heading {
            Layout.topMargin: 4
            text: qsTr("Last problems")
        }
        Text {
            Layout.fillWidth: true
            visible: popup.lastProblems.length === 0
            text: qsTr("No problem in this session")
            color: Theme.textFaint
            font.pixelSize: Theme.fontSmall
        }
        ListView {
            id: historyList
            Layout.fillWidth: true
            visible: popup.lastProblems.length > 0
            // (five in sight, the others scroll)
            Layout.preferredHeight: Math.min(count, 5) * 20
            model: popup.lastProblems
            clip: true
            interactive: count > 5
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { visible: historyList.interactive }
            delegate: Text {
                required property var modelData
                width: historyList.width
                height: 20
                verticalAlignment: Text.AlignVCenter
                text: popup.historyText(modelData)
                color: popup.tone(modelData.level)
                font.pixelSize: Theme.fontSmall
                font.weight: modelData.running ? Font.DemiBold : Font.Normal
                elide: Text.ElideRight
            }
        }
    }
}
