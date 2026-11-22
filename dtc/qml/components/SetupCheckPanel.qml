/*
  DMX Total Control
  SetupCheckPanel.qml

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
 * «Revisión del montaje» (Parte 2 · 6): what will go wrong on stage with the
 * show open, on this computer (Core.check), beside the page, which stays
 * usable: fix something and its row goes. Three levels (grave, warnings,
 * information), a row per problem with a click to where it is fixed (its
 * first action: actionWanted, Main.qml window.showProblem()), the other
 * actions and «Está bien así» / «Ocultar por ahora» in its «⋯», and below,
 * folded, what was marked as fine and what is hidden for now.
 *
 * As Parte 2 · 0.6 says: it never takes the keyboard focus and Esc never
 * closes it (Esc stays Stop all, one press away): its × or the button
 * «Revisar» close it. The «⋯» menu gives the focus back when it closes.
 * The actions that change the show (enable a device, the stage, another
 * address, a mark) wait for the screens to be unlocked (setupLocked).
 */
Drawer {
    id: panel

    /** The screens are locked (Main.qml window.setupLocked) */
    property bool setupLocked: false
    /** An action of a problem ($action: its id, $value), Main.qml does it */
    signal actionWanted(var problem, string action, var value)
    /** What happened, for a toast */
    signal message(string text, bool isError)

    /** The rows folded below: marked as fine, hidden for now */
    property bool ignoredOpen: false
    property bool hiddenOpen: false

    readonly property var problems: Core.check.problems
    readonly property var ignored: Core.check.ignoredProblems
    readonly property var hiddenList: Core.check.hiddenProblems
    /** (w6fix) Hidden for now, grave or warnings: still there (the list is of
     *  this run). With nothing else to show, no «Todo en orden» then */
    readonly property int hiddenGrave: hiddenList.filter(p => p.severity === "grave").length
    readonly property int hiddenSerious: hiddenList.filter(p => p.severity === "grave" || p.severity === "warning").length

    /** The actions that change the show or this computer's patch: not
     *  while the screens are locked */
    function isFixing(action) {
        return ["enable", "growStage", "useAddress", "chooseAddress", "importTable", "ledsOff"].indexOf(action) >= 0
    }
    /** The glyph of an area (Theme) */
    function areaGlyph(area) {
        switch (area) {
        case "outputs": return Theme.iconPlug
        case "network": return Theme.iconNetwork
        case "controllers": return Theme.iconTarget
        case "fixtures": return Theme.iconLight
        case "files": return Theme.iconFile
        case "plan": return Theme.iconGrid
        case "follow": return Theme.iconLocate
        case "channels": return Theme.iconSliders
        case "names": return Theme.iconCopy
        case "mappings": return Theme.iconLink
        case "gdtf": return Theme.iconCloud
        default: return Theme.iconWarning
        }
    }
    /** The colour of a level, readable on $bg */
    function tone(severity) {
        return severity === "grave" ? Theme.danger : severity === "warning" ? Theme.warning : Theme.accent
    }
    /** The glyph of an action of the «⋯» */
    function actionGlyph(action) {
        switch (action) {
        case "useAddress":
        case "chooseAddress": return Theme.iconNetwork
        case "enable":
        case "ledsOff": return Theme.iconPower
        case "showFixtures": return Theme.iconLight
        case "searchGdtf": return Theme.iconSearch
        case "growStage": return Theme.iconExpand
        case "checkGdtf": return Theme.iconRefresh
        case "importTable": return Theme.iconImport
        default: return Theme.iconChevronRight
        }
    }
    /** The time of the list, «21:14» ("" never) */
    function clock(time) {
        return time && !isNaN(time.getTime()) ? time.toLocaleTimeString(Qt.locale(), "HH:mm") : ""
    }
    /** A problem's first action (its row's click and button), or null */
    function mainAction(problem) {
        return problem.actions && problem.actions.length > 0 ? problem.actions[0] : null
    }
    function run(problem, action) {
        if (!action || (setupLocked && isFixing(action.id)))
            return
        panel.actionWanted(problem, action.id, action.value)
    }
    /** «Está bien así»: saved with the show */
    function markFine(problem) {
        if (setupLocked)
            return
        if (Core.check.ignore(problem.key))
            panel.message(qsTr("Marked as fine in this show: it is saved with the show"), false)
    }
    /** «Ocultar por ahora» */
    function hideForNow(problem) {
        Core.check.hideForNow(problem.key)
        panel.message(qsTr("Hidden until the show is opened again, or the network or the devices change"), false)
    }
    /** The «⋯» of a row, under its $button */
    function openMenu(problem, button) {
        rowMenu.openFor(problem, button)
    }
    readonly property bool menuOpen: rowMenu.visible

    edge: Qt.RightEdge
    width: Math.min(520, Math.max(380, parent ? parent.width * 0.4 : 520))
    modal: false
    dim: false
    // (never by a drag from the edge, never closed by a click beside it nor
    // by Esc, never the keyboard focus)
    interactive: false
    closePolicy: Popup.NoAutoClose
    focus: false
    padding: 0

    onOpened: Core.check.panelOpen = true
    onClosed: Core.check.panelOpen = false

    background: Rectangle {
        color: Theme.surface
        Rectangle { width: 1; height: parent.height; color: Theme.border }
    }

    /** A chip of a count of the header */
    component CountChip: Rectangle {
        id: chip
        property string label: ""
        property color tint: Theme.accent
        property bool lit: true
        implicitWidth: chipRow.implicitWidth + 18
        implicitHeight: 24
        radius: 12
        color: lit ? Qt.alpha(tint, 0.16) : "transparent"
        border.color: lit ? Qt.alpha(tint, 0.6) : Theme.border
        Row {
            id: chipRow
            anchors.centerIn: parent
            spacing: 6
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 8; height: 8; radius: 4
                color: chip.lit ? chip.tint : Theme.textFaint
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: chip.label
                color: chip.lit ? Theme.text : Theme.textFaint
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
            }
        }
    }

    /** The title of a part of the list (GRAVES, AVISOS…) */
    component SectionLabel: Text {
        Layout.fillWidth: true
        topPadding: 10
        bottomPadding: 2
        color: Theme.textDim
        font.pixelSize: Theme.fontSmall
        font.weight: Font.Bold
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 0.8
        elide: Text.ElideRight
    }

    /** One problem: its area, its title and detail, its first action and
     *  «⋯» (folded: muted, with its own button instead). (An inline
     *  component doesn't see the ids of this file: the panel is its owner) */
    component ProblemRow: Rectangle {
        id: row
        property var owner: null
        property var problem: ({})
        /** "": a row of the list; "ignored", "hidden": of the parts below */
        property string kind: ""
        readonly property var action: owner ? owner.mainAction(problem) : null
        readonly property color toneColor: owner ? owner.tone(problem.severity) : Theme.accent
        readonly property bool actionLocked: !!action && !!owner && owner.setupLocked && owner.isFixing(action.id)

        Layout.fillWidth: true
        implicitHeight: Math.max(52, rowLayout.implicitHeight + 16)
        radius: Theme.radiusSmall
        color: kind.length === 0 && rowMouse.containsMouse && !!action ? Theme.surfaceHover : Theme.surfaceRaised
        opacity: kind.length > 0 ? 0.75 : 1
        clip: true

        // its level, along its left edge
        Rectangle {
            width: 3
            height: parent.height
            color: row.toneColor
        }
        // (a click anywhere on it: its first action)
        MouseArea {
            id: rowMouse
            anchors.fill: parent
            hoverEnabled: true
            enabled: row.kind.length === 0
            cursorShape: row.action && !row.actionLocked ? Qt.PointingHandCursor : Qt.ArrowCursor
            onClicked: if (row.owner) row.owner.run(row.problem, row.action)
        }
        // (w6fix: the whole title and detail when either is cut, also on a
        // folded row, whose MouseArea is off: a HoverHandler on the texts
        // only, never on the buttons, which have tooltips of their own)
        ToolTip.text: (row.problem.title || "") + (row.problem.detail ? "\n" + row.problem.detail : "")
        ToolTip.visible: textHover.hovered && (titleText.truncated || detailText.truncated)
        ToolTip.delay: 600

        RowLayout {
            id: rowLayout
            anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; leftMargin: 14; rightMargin: 8 }
            spacing: 10

            IconLabel {
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: 2
                Layout.preferredWidth: 18
                icon: row.owner ? row.owner.areaGlyph(row.problem.area) : ""
                size: 14
                color: Theme.readable(row.toneColor, Theme.surfaceRaised)
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                HoverHandler { id: textHover }
                // (w6fix: two lines, the end of a title says what is wrong)
                Text {
                    id: titleText
                    Layout.fillWidth: true
                    text: row.problem.title || ""
                    color: Theme.text
                    font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
                Text {
                    id: detailText
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: row.problem.detail || ""
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
            }
            // its first action («Ir a Salidas», «Ver en el plano»…)
            AppButton {
                visible: row.kind.length === 0 && !!row.action
                Layout.alignment: Qt.AlignVCenter
                text: row.action ? row.action.text : ""
                implicitHeight: 28
                enabled: !row.actionLocked
                onClicked: if (row.owner) row.owner.run(row.problem, row.action)
            }
            // the other actions, «Está bien así», «Ocultar por ahora»
            AppButton {
                id: moreButton
                visible: row.kind.length === 0
                Layout.alignment: Qt.AlignVCenter
                text: "⋯"
                flat: true
                implicitHeight: 28
                leftPadding: 8
                rightPadding: 8
                ToolTip.text: qsTr("More")
                ToolTip.visible: hovered && !!row.owner && !row.owner.menuOpen
                ToolTip.delay: 500
                onClicked: if (row.owner) row.owner.openMenu(row.problem, moreButton)
            }
            // folded: show it again
            AppButton {
                visible: row.kind.length > 0
                Layout.alignment: Qt.AlignVCenter
                text: row.kind === "ignored" ? qsTr("Warn again") : qsTr("Show again")
                implicitHeight: 28
                enabled: row.kind !== "ignored" || (!!row.owner && !row.owner.setupLocked)
                onClicked: {
                    if (row.kind === "ignored")
                        Core.check.unignore(row.problem.key)
                    else
                        Core.check.unhide(row.problem.key)
                }
            }
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        // the header: what, of which show, when; again; ×
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            color: Theme.surfaceRaised
            Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: Theme.border }
            RowLayout {
                anchors { fill: parent; leftMargin: 14; rightMargin: 8 }
                spacing: 8
                IconLabel { icon: Theme.iconClipboardCheck; size: 16; color: Theme.textDim }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Rig check")
                        color: Theme.text
                        font.weight: Font.Bold
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.fillWidth: true
                        text: Core.showTitle + (panel.clock(Core.check.checkedAt).length > 0
                                                ? "  ·  " + qsTr("checked at %1").arg(panel.clock(Core.check.checkedAt)) : "")
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                }
                AppButton {
                    text: qsTr("Check again")
                    iconGlyph: Theme.iconRefresh
                    flat: true
                    implicitHeight: 30
                    ToolTip.text: qsTr("Everything again now: the network cards, the devices and the missing files read again")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: Core.check.run(true)
                }
                AppButton {
                    iconGlyph: Theme.iconClose
                    flat: true
                    implicitHeight: 30
                    ToolTip.text: qsTr("Close")
                    ToolTip.visible: hovered
                    onClicked: panel.close()
                }
            }
        }

        // how many of each
        Flow {
            Layout.fillWidth: true
            Layout.leftMargin: 14
            Layout.rightMargin: 14
            Layout.topMargin: 10
            Layout.bottomMargin: 4
            spacing: 6
            CountChip {
                label: qsTr("%n grave", "", Core.check.graveCount)
                tint: Theme.danger
                lit: Core.check.graveCount > 0
            }
            CountChip {
                label: qsTr("%n warning(s)", "", Core.check.warningCount)
                tint: Theme.warning
                lit: Core.check.warningCount > 0
            }
            CountChip {
                label: qsTr("%n information", "", Core.check.infoCount)
                tint: Theme.accent
                lit: Core.check.infoCount > 0
            }
        }

        Flickable {
            id: flick
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentHeight: list.implicitHeight + 24
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            ColumnLayout {
                id: list
                x: 14
                y: 4
                width: flick.width - 28
                spacing: 6

                // nothing to say: what was looked at (not «everything works»).
                // (w6fix: with something grave or a warning hidden for now,
                // still there, never «Todo en orden» nor its green tick: how
                // many are hidden, the grave ones said)
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 24
                    visible: panel.problems.length === 0
                    spacing: 8
                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        width: 48; height: 48; radius: 24
                        readonly property color tint: panel.hiddenSerious > 0 ? Theme.textDim : Theme.success
                        color: Qt.alpha(tint, 0.16)
                        border.color: Qt.alpha(tint, 0.6)
                        IconLabel {
                            anchors.centerIn: parent
                            icon: panel.hiddenSerious > 0 ? Theme.iconEyeSlash : Theme.iconCheck
                            size: 20
                            color: panel.hiddenSerious > 0 ? Theme.textDim : Theme.readable(Theme.success)
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: panel.hiddenSerious > 0 ? qsTr("Nothing in view: %n hidden for now", "", panel.hiddenSerious)
                                                      : qsTr("All in order")
                        color: Theme.text
                        font.pixelSize: Theme.fontLarge
                        font.weight: Font.Bold
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        visible: panel.hiddenGrave > 0
                        text: qsTr("%n of them grave: still there", "", panel.hiddenGrave)
                        color: Theme.readable(Theme.danger, Theme.surface)
                        font.weight: Font.DemiBold
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        readonly property var looked: Core.check.looked
                        text: qsTr("Looked at: %1, %2, %3, %4")
                              .arg(qsTr("%n fixture(s)", "", looked.fixtures || 0))
                              .arg(qsTr("%n universe(s) with an output", "", looked.universes || 0))
                              .arg(qsTr("%n controller(s) connected", "", looked.controllers || 0))
                              .arg(qsTr("%n missing file(s)", "", looked.missingFiles || 0))
                        color: Theme.textDim
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: qsTr("It looks at the show and this computer, not at the light on stage")
                        color: Theme.textFaint
                        font.pixelSize: Theme.fontSmall
                    }
                }

                // grave, warnings, information: each part only with rows
                Repeater {
                    model: [{ severity: "grave", title: qsTr("Grave") },
                            { severity: "warning", title: qsTr("Warnings") },
                            { severity: "info", title: qsTr("Information") }]
                    delegate: ColumnLayout {
                        id: part
                        required property var modelData
                        readonly property var rows: panel.problems.filter(p => p.severity === modelData.severity)
                        Layout.fillWidth: true
                        visible: rows.length > 0
                        spacing: 6
                        SectionLabel {
                            text: part.modelData.title
                            color: Theme.readable(panel.tone(part.modelData.severity), Theme.surface)
                        }
                        Repeater {
                            model: part.rows
                            delegate: ProblemRow {
                                required property var modelData
                                owner: panel
                                problem: modelData
                            }
                        }
                    }
                }

                // folded: marked as fine (saved with the show), hidden for now
                Repeater {
                    model: [{ kind: "ignored" }, { kind: "hidden" }]
                    delegate: ColumnLayout {
                        id: folded
                        required property var modelData
                        readonly property bool isIgnored: modelData.kind === "ignored"
                        readonly property var rows: isIgnored ? panel.ignored : panel.hiddenList
                        readonly property bool open: isIgnored ? panel.ignoredOpen : panel.hiddenOpen
                        Layout.fillWidth: true
                        Layout.topMargin: 6
                        visible: rows.length > 0
                        spacing: 6
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 32
                            radius: Theme.radiusSmall
                            color: foldMouse.containsMouse ? Theme.surfaceHover : "transparent"
                            MouseArea {
                                id: foldMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    if (folded.isIgnored)
                                        panel.ignoredOpen = !panel.ignoredOpen
                                    else
                                        panel.hiddenOpen = !panel.hiddenOpen
                                }
                            }
                            RowLayout {
                                anchors { fill: parent; leftMargin: 4; rightMargin: 4 }
                                spacing: 8
                                IconLabel {
                                    icon: folded.open ? Theme.iconChevronDown : Theme.iconChevronRight
                                    size: 10
                                    color: Theme.textDim
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: folded.isIgnored ? qsTr("Marked as fine (%1)").arg(folded.rows.length)
                                                           : qsTr("Hidden for now (%1)").arg(folded.rows.length)
                                    color: Theme.textDim
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }
                            }
                        }
                        Repeater {
                            model: folded.open ? folded.rows : []
                            delegate: ProblemRow {
                                required property var modelData
                                owner: panel
                                problem: modelData
                                kind: folded.modelData.kind
                            }
                        }
                    }
                }
            }
        }
    }

    // the «⋯» of a row: its other actions (another address, enable, the
    // stage…), then «Está bien así» (the content of the show) and «Ocultar
    // por ahora». It gives the focus back when it closes (Esc is Stop all)
    ActionMenu {
        id: rowMenu
        property var problem: ({})
        /** Its entries: { text, glyph, action, value } */
        property var entries: []
        /** Where the focus was before it opened */
        property Item returnFocus: null
        property var returnWindow: null

        function openFor(problem, button) {
            rowMenu.problem = problem
            let list = []
            const actions = problem.actions || []
            for (let i = 1; i < actions.length; i++) {
                const a = actions[i]
                // (one entry for each address offered)
                if (a.id === "chooseAddress" && a.value && a.value.addresses) {
                    for (const address of a.value.addresses)
                        list.push({ text: qsTr("Use %1").arg(address), glyph: panel.actionGlyph(a.id),
                                    action: "useAddress", value: { from: a.value.from, to: address } })
                } else {
                    list.push({ text: a.text, glyph: panel.actionGlyph(a.id), action: a.id, value: a.value })
                }
            }
            rowMenu.entries = list
            rowMenu.returnFocus = button.Window.activeFocusItem
            rowMenu.returnWindow = button.Window.window
            rowMenu.popupBelow(button, true)
        }

        MenuHeader {
            glyph: panel.areaGlyph(rowMenu.problem.area || "")
            glyphColor: Theme.readable(panel.tone(rowMenu.problem.severity || "info"), Theme.surface)
            ringColor: panel.tone(rowMenu.problem.severity || "info")
            title: rowMenu.problem.title || ""
        }
        Instantiator {
            model: rowMenu.entries
            delegate: ActionMenuItem {
                required property var modelData
                text: modelData.text
                glyph: modelData.glyph
                enabled: !(panel.setupLocked && panel.isFixing(modelData.action))
                hint: panel.setupLocked && panel.isFixing(modelData.action) ? qsTr("Locked") : ""
                onTriggered: panel.actionWanted(rowMenu.problem, modelData.action, modelData.value)
            }
            // (after the header)
            onObjectAdded: (index, object) => rowMenu.insertItem(index + 1, object)
            onObjectRemoved: (index, object) => rowMenu.removeItem(object)
        }
        MenuSection { shown: rowMenu.entries.length > 0 }
        ActionMenuItem {
            shown: !!rowMenu.problem.ignorable
            text: qsTr("It's fine like this")
            glyph: Theme.iconCheck
            enabled: shown && !panel.setupLocked
            hint: panel.setupLocked ? qsTr("Locked") : ""
            tip: qsTr("Not warned again in this show (it is saved with it). Another case, as another fixture on that spot, is warned")
            onTriggered: panel.markFine(rowMenu.problem)
        }
        ActionMenuItem {
            text: qsTr("Hide for now")
            glyph: Theme.iconEyeSlash
            tip: qsTr("Until the show is opened again, or the network cards or the devices of this computer change")
            onTriggered: panel.hideForNow(rowMenu.problem)
        }
    }
    Connections {
        target: rowMenu
        function onClosed() {
            const item = rowMenu.returnFocus
            const win = rowMenu.returnWindow
            rowMenu.returnFocus = null
            rowMenu.returnWindow = null
            if (item && item.visible && item.enabled)
                item.forceActiveFocus()
            else if (win && win.contentItem)
                win.contentItem.forceActiveFocus()
        }
    }
}
