/*
  DMX Total Control
  OptionsPage.qml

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

/** Application options, fixture library management and about */
Item {
    id: page

    /** The downloaded update is to be installed now (Main closes the program) */
    signal installUpdate()
    /** The manual and the first steps guide are wanted (Main has them) */
    signal manualWanted()
    signal guideWanted()
    /** A page of the manual is wanted (its name: "opciones") */
    signal helpWanted(string name)
    /** «Fixtures of this show» is wanted (Main has the dialog) */
    signal showFixturesWanted()
    /** «Contar un fallo» is wanted, with the sessions to choose from (Main
     *  has the dialog; Parte 2 · 2) */
    signal crashReportWanted()
    /** (barra de pestañas · ola 1) «Personalizar la barra» is wanted (Main
     *  asks the password of the setup first when it is locked) */
    signal railWanted()
    /** A recent show, clicked */
    signal showWanted(string path)
    /** The pages for «Página al arrancar», in the order of the rail:
     *  { id, text } (Main.qml) */
    property var pageChoices: []
    /** Its choices: Live stored as "", then each page, then the last one */
    readonly property var startChoices: pageChoices.map(p => ({ code: p.id === "live" ? "" : p.id, name: p.text }))
                                        .concat([{ code: "last", name: qsTr("The last one I used") }])
    /** The choice shown: the page saved, Live when this version hasn't it */
    function startIndex() {
        const k = startChoices.findIndex(c => c.code === Core.settings.startPage)
        return k >= 0 ? k : Math.max(0, startChoices.findIndex(c => c.code === ""))
    }

    /** (Parte 2 · 3a) How many versions are kept when the page is shown:
     *  lowering them says how many the next Save of the show open takes
     *  away (from the last list read: no disk) */
    property int versionsKeepShown: 20
    property int versionsDaysShown: 30
    function rememberVersions() {
        versionsKeepShown = Core.settings.versionsKeep
        versionsDaysShown = Core.settings.versionsDays
    }
    onVisibleChanged: if (visible) {
        rememberVersions()
        // (3b: the files of the show open, by where they are: strings only)
        Core.backup.refreshOutsideFiles()
        // («Visualizador 3D»: installed or removed meanwhile)
        Core.visualizer.refreshProgram()
        // (w6fix: why «Elegir…» refused a folder was for that moment)
        page.backupRefusal = ""
    }
    Component.onCompleted: {
        rememberVersions()
        sections = titlesIn(optionsScroll.contentItem.contentItem)
    }

    /** (Parte 2 · 3b) Why «Elegir…» refused the folder chosen last (Core.backup
     *  says it); empty: taken, or nothing chosen yet */
    property string backupRefusal: ""
    /** The state of the second copy (Core.backup.state), and its colour on
     *  this page: amber waiting or not answering, red failing. The page
     *  never looks at that folder itself: only Core.backup's worker does */
    readonly property string backupState: Core.backup.state
    readonly property bool backupProblem: backupState === "waiting" || backupState === "failing" || Core.backup.notResponding
    readonly property color backupColor: backupState === "failing" ? Theme.readable(Theme.danger, Theme.surface)
                                       : backupProblem ? Theme.readableOn(Theme.warning, Theme.surface)
                                       : backupState === "ok" && Core.backup.lastCopy.show !== undefined ? Theme.readable(Theme.success, Theme.surface)
                                       : Theme.textDim
    /** The first names of $names, «…» after them when there are more */
    function someNames(names) {
        return names.slice(0, 4).join(", ") + (names.length > 4 ? ", …" : "")
    }
    readonly property int versionsRemoved: {
        // (read again with the list and the show)
        const listed = Core.versions.list.length + Core.versions.count
        const keep = Core.settings.versionsKeep
        const days = Core.settings.versionsDays
        if (!Core.settings.versionsEnabled || listed < 0 || (keep >= versionsKeepShown && days >= versionsDaysShown))
            return 0
        const removed = Core.versions.pruneCount(keep, days)
        // (at the limit a Save already takes the oldest away: only more counts)
        return removed > Core.versions.pruneCount(versionsKeepShown, versionsDaysShown) ? removed : 0
    }

    readonly property var themes: [
        { code: "dark", name: qsTr("Dark") },
        { code: "light", name: qsTr("Light") },
        { code: "contrast", name: qsTr("High contrast") },
        { code: "night", name: qsTr("Night (dimmed)") }
    ]

    readonly property var languages: [
        { code: "", name: qsTr("System language") },
        { code: "es_ES", name: "Español" },
        { code: "en_US", name: "English" },
        { code: "pt_BR", name: "Português" },
        { code: "fr_FR", name: "Français" },
        { code: "it_IT", name: "Italiano" },
        { code: "de_DE", name: "Deutsch" }
    ]

    /** (Parte 2 · 5, w5fix) «Abrir Opciones» of the health pilot: the
     *  section of $section ("autosave", "remote", (3b) "backup": the second
     *  copy; another one, "": the top) scrolled into sight, flashing twice,
     *  as the rows of Outputs */
    property string flashSection: ""
    property bool flashLit: false
    property int flashSteps: 0
    function reveal(section) {
        flashSection = section === "autosave" || section === "remote" || section === "backup" ? section : ""
        // (a frame later: the page was just made current, laid out then)
        revealTimer.restart()
    }
    function scrollTo(target) {
        const flick = optionsScroll.contentItem
        if (target && flick && flick.contentItem) {
            const y = target.mapToItem(flick.contentItem, 0, 0).y
            flick.contentY = Math.max(0, Math.min(y - 8, flick.contentHeight - flick.height))
        }
    }
    /** The titles of the sections, in order */
    property var sections: []
    function titlesIn(item) {
        let found = []
        for (const child of item.children)
            found = found.concat(child.isTitle ? [child] : titlesIn(child))
        return found
    }
    Timer {
        id: revealTimer
        interval: 60
        onTriggered: {
            const flick = optionsScroll.contentItem
            // (the second copy: with the title of its section when the whole
            // section fits on the screen)
            const backupTarget = flick && backupSection.y + backupSection.height - versionsTitle.y + 16 <= flick.height
                                 ? versionsTitle : backupSection
            const target = page.flashSection === "autosave" ? autosaveTitle
                         : page.flashSection === "remote" ? remotePanel
                         : page.flashSection === "backup" ? backupTarget : null
            page.scrollTo(target)
            page.flashSteps = 4
            page.flashLit = target !== null
            flashTimer.restart()
        }
    }
    Timer {
        id: flashTimer
        interval: 260
        repeat: true
        onTriggered: {
            page.flashSteps--
            page.flashLit = page.flashSteps > 0 && page.flashSteps % 2 === 0
            if (page.flashSteps <= 0) {
                stop()
                page.flashSection = ""
            }
        }
    }
    /** (Parte 2 · 5) The health pilot's autosave failure now (null: none):
     *  its text and detail, this screen only */
    readonly property var autosaveProblem: Core.health.problems.find(p => p.source === "autosave") || null

    component SectionTitle: Text {
        readonly property bool isTitle: true
        color: Theme.textDim
        font.pixelSize: Theme.fontSmall
        font.weight: Font.Bold
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 0.8
        topPadding: 8
    }

    component OptionRow: RowLayout {
        property alias label: labelText.text
        property alias hint: hintText.text
        Layout.fillWidth: true
        spacing: 12
        Column {
            Layout.fillWidth: true
            Text { id: labelText; color: Theme.text; font.pixelSize: Theme.fontNormal }
            Text { id: hintText; color: Theme.textFaint; font.pixelSize: Theme.fontSmall; visible: text.length > 0; width: parent.width; wrapMode: Text.WordWrap }
        }
    }

    // the groups the show stop lights (none: every light)
    Popup {
        id: stopGroups
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(380, parent.width - 80)
        modal: true
        padding: 16
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

        contentItem: ColumnLayout {
            spacing: 8
            Text {
                Layout.fillWidth: true
                text: qsTr("Groups the show stop lights")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                visible: Core.patch.groups.length === 0
                text: qsTr("The show has no fixture groups (Patch)")
                color: Theme.textDim
                wrapMode: Text.WordWrap
            }
            AppScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(320, groupColumn.implicitHeight)
                visible: Core.patch.groups.length > 0
                clip: true
                Column {
                    id: groupColumn
                    width: parent.width
                    Repeater {
                        model: Core.patch.groups
                        CheckBox {
                            required property var modelData
                            text: modelData.name
                            checked: Core.safety.showStopGroups.indexOf(modelData.id) >= 0
                            onToggled: {
                                let ids = Core.safety.showStopGroups.slice()
                                if (checked && ids.indexOf(modelData.id) < 0)
                                    ids.push(modelData.id)
                                else if (!checked)
                                    ids = ids.filter(id => id !== modelData.id)
                                Core.safety.showStopGroups = ids
                            }
                        }
                    }
                }
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Only their lights: their smoke, hazers, strobes and lasers never. None chosen: every light")
                color: Theme.textFaint
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                AppButton { text: qsTr("Close"); primary: true; onClicked: stopGroups.close() }
            }
        }
    }

    AppFileDialog {
        id: gdtfDialog
        kind: "fixtures"
        title: qsTr("Import GDTF fixtures")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("GDTF fixtures (*.gdtf *.zip)"), qsTr("All files (*)")]
        onAccepted: Core.library.importFiles(selectedFiles)
    }
    // GDTF-Share: its fixtures searched, downloaded and converted
    GdtfShareDialog { id: shareDialog }
    AppFileDialog {
        id: importDialog
        kind: "fixtures"
        title: qsTr("Import fixture definitions")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Fixture definitions (*.qxf *.gdtf *.zip)"), qsTr("All files (*)")]
        onAccepted: Core.library.importFiles(selectedFiles)
    }
    // (Parte 2 · 3b) «Elegir…» of the second copy. It doesn't start in that
    // folder: the window never looks at it (a stick that hangs, a share of
    // the backup laptop asleep). Refused (the folder of the show, a versions
    // folder): why, under its row
    FolderDialog {
        id: backupFolderDialog
        title: qsTr("Folder of the second copy")
        onAccepted: page.backupRefusal = Core.backup.chooseFolder(selectedFolder)
    }
    // («Visualizador 3D») its program, chosen by hand
    FileDialog {
        id: visualizerDialog
        title: qsTr("Program of the 3D visualizer")
        nameFilters: [qsTr("Programs (*.exe)")]
        onAccepted: Core.visualizer.chooseProgram(selectedFile)
    }

    ColumnLayout {
        anchors { fill: parent; margins: 16 }
        spacing: 14

        Text {
            text: qsTr("Options")
            color: Theme.text
            font.pixelSize: Theme.fontTitle
            font.weight: Font.Bold
        }

        Flow {
            Layout.fillWidth: true
            spacing: 4
            Repeater {
                model: page.sections
                AppButton {
                    required property var modelData
                    required property int index
                    objectName: "optionsGo" + index
                    text: modelData.text
                    textSize: Theme.fontSmall
                    implicitHeight: 28
                    onClicked: page.scrollTo(modelData)
                }
            }
        }

        AppScrollView {
            id: optionsScroll
            objectName: "optionsScroll"
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true

            RowLayout {
                width: parent.width
                spacing: 12

                // left column: application
                Panel {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredHeight: appColumn.implicitHeight + 24

                    // (Parte 2 · 5, w5fix) the autosave section flashing,
                    // behind its rows (reveal())
                    Rectangle {
                        x: 4
                        y: appColumn.y + autosaveTitle.y
                        width: parent.width - 8
                        height: autosaveEnd.y + autosaveEnd.height - autosaveTitle.y + 8
                        radius: Theme.radiusSmall
                        visible: page.flashLit && page.flashSection === "autosave"
                        color: Qt.alpha(Theme.warning, 0.28)
                        border.color: Theme.warning
                    }
                    // (Parte 2 · 3b) the second copy flashing, for the pilot
                    Rectangle {
                        x: 4
                        y: appColumn.y + backupSection.y - 6
                        width: parent.width - 8
                        height: backupSection.height + 12
                        radius: Theme.radiusSmall
                        visible: page.flashLit && page.flashSection === "backup"
                        color: Qt.alpha(Theme.warning, 0.28)
                        border.color: Theme.warning
                    }

                    ColumnLayout {
                        id: appColumn
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                        spacing: 12

                        SectionTitle { text: qsTr("General") }
                        OptionRow {
                            label: qsTr("Language")
                            hint: qsTr("Applied the next time the application starts")
                            ComboBox {
                                Layout.preferredWidth: 200
                                textRole: "name"
                                model: page.languages
                                currentIndex: Math.max(0, page.languages.findIndex(l => l.code === Core.settings.language))
                                onActivated: (i) => Core.settings.language = page.languages[i].code
                            }
                        }
                        OptionRow {
                            label: qsTr("Theme")
                            hint: qsTr("Light for bright rooms, high contrast to read from afar, night for a dark booth. The remote control follows it too")
                            ComboBox {
                                Layout.preferredWidth: 200
                                textRole: "name"
                                model: page.themes
                                currentIndex: Math.max(0, page.themes.findIndex(t => t.code === Core.settings.theme))
                                onActivated: (i) => Core.settings.theme = page.themes[i].code
                            }
                        }
                        OptionRow {
                            label: qsTr("Size of the interface")
                            hint: qsTr("Smaller for small laptops, bigger for touch screens. Applied the next time the application starts")
                            SpinBox {
                                from: 80; to: 150; stepSize: 10
                                value: Core.settings.uiScale
                                textFromValue: (v) => v + " %"
                                valueFromText: (t) => parseInt(t)
                                onValueModified: Core.settings.uiScale = value
                            }
                        }
                        OptionRow {
                            label: qsTr("Open the last show at startup")
                            AppSwitch { checked: Core.settings.openLastShow; onToggled: Core.settings.openLastShow = checked }
                        }
                        // (barra de pestañas · ola 1) never a password at start
                        OptionRow {
                            label: qsTr("Page at startup")
                            hint: qsTr("Live after an unexpected close or when the screen of the page is locked. Not when the SHOW opens full screen")
                            ComboBox {
                                Layout.preferredWidth: 200
                                textRole: "name"
                                model: page.startChoices
                                currentIndex: page.startIndex()
                                onActivated: (i) => Core.settings.startPage = page.startChoices[i].code
                            }
                        }
                        OptionRow {
                            label: qsTr("Tab bar")
                            hint: qsTr("Which tabs are on the left, and in which order, on this computer. Also with a right click on the bar")
                            AppButton {
                                text: qsTr("Customize…")
                                iconGlyph: Theme.iconSliders
                                onClicked: page.railWanted()
                            }
                        }
                        // Parte 2 · 6: the notice of the check of the setup
                        OptionRow {
                            label: qsTr("Check the rig when a show opens")
                            hint: qsTr("A few seconds after a show opens, a bar says what is serious (on the SHOW and in Live, a message). «Check» in Patch, Outputs and Mappings always lists it")
                            AppSwitch { checked: Core.settings.checkOnOpen; onToggled: Core.settings.checkOnOpen = checked }
                        }

                        // the SHOW full screen at startup, and the lock
                        SectionTitle { text: qsTr("SHOW and lock") }
                        OptionRow {
                            label: qsTr("Open the SHOW full screen at startup")
                            hint: qsTr("For installations and kiosks")
                            AppSwitch { checked: Core.settings.startShowFullScreen; onToggled: Core.settings.startShowFullScreen = checked }
                        }
                        OptionRow {
                            label: qsTr("…and locked")
                            hint: qsTr("Only the SHOW, without navigation: hold the lock button to leave (with the password, if there is one)")
                            enabled: Core.settings.startShowFullScreen
                            AppSwitch { checked: Core.settings.startShowLocked; onToggled: Core.settings.startShowLocked = checked }
                        }
                        OptionRow {
                            label: qsTr("Lock screens")
                            hint: Core.settings.lockedScreens.length > 0 ? qsTr("Locked now. Also with the padlock in the top bar")
                                                                       : qsTr("Setup, programming or SHOW editing, with a password or without. Also with the padlock in the top bar")
                            AppButton {
                                text: Core.settings.lockedScreens.length > 0 ? qsTr("Unlock…") : qsTr("Lock…")
                                iconGlyph: Core.settings.lockedScreens.length > 0 ? Theme.iconUnlock : Theme.iconLock
                                onClicked: Core.settings.lockedScreens.length > 0 ? optionsLock.openUnlock(() => Core.settings.lockedScreens = [])
                                                                                  : optionsLock.openLock()
                            }
                        }

                        // the computer and the program during the show
                        SectionTitle { text: qsTr("Safety during the show") }
                        OptionRow {
                            label: qsTr("Keep the computer awake")
                            hint: qsTr("Windows doesn't put the computer to sleep nor turn the screen off while the program is open")
                            AppSwitch { checked: Core.settings.keepAwake; onToggled: Core.settings.keepAwake = checked }
                        }
                        OptionRow {
                            label: qsTr("Show mode")
                            hint: qsTr("Closing the program or opening another show asks to hold a button. Locking the SHOW turns it on")
                            AppSwitch { checked: Core.settings.showMode; onToggled: Core.settings.showMode = checked }
                        }
                        OptionRow {
                            label: qsTr("Stop all with a fade")
                            hint: qsTr("The functions fade out in this time (0: at once). Esc twice: at once. For 10 seconds Ctrl+Z brings back what it stopped")
                            TimeSpin {
                                implicitWidth: 150
                                from: 0
                                to: 50
                                engineValue: Core.settings.stopAllFadeMs
                                onEdited: (ms) => Core.settings.stopAllFadeMs = ms
                            }
                        }
                        OptionRow {
                            label: qsTr("Disarm the special effects unused after")
                            hint: qsTr("Minutes without a fire (0: never). Never while one fires")
                            SpinBox {
                                from: 0; to: 120; editable: true
                                value: Core.settings.autoDisarmMinutes
                                textFromValue: (v) => v === 0 ? qsTr("Never") : qsTr("%1 min").arg(v)
                                valueFromText: (t) => { const n = parseInt(t); return isNaN(n) ? 0 : n }
                                onValueModified: Core.settings.autoDisarmMinutes = value
                            }
                        }
                        // what the computer says (read only: nothing of Windows is changed)
                        OptionRow {
                            visible: Core.power.onBattery
                            label: qsTr("Running on battery")
                            hint: Core.power.batteryPercent >= 0 ? qsTr("%1 % left: plug in the charger").arg(Core.power.batteryPercent)
                                                                 : qsTr("Plug in the charger")
                            IconLabel { icon: Theme.iconWarning; size: 16; color: Theme.readable(Theme.danger, Theme.surface) }
                        }
                        OptionRow {
                            visible: Core.power.usbSelectiveSuspend
                            label: qsTr("USB selective suspend is on")
                            hint: qsTr("Windows may suspend the USB ports that seem idle, and the DMX interface with them. It is a setting of the power plan of Windows")
                            AppButton {
                                text: qsTr("How to turn it off")
                                onClicked: page.helpWanted("opciones#usb-selective-suspend")
                            }
                        }
                        // the show stop: what it lights and how much (saved with the show)
                        Column {
                            Layout.fillWidth: true
                            Layout.topMargin: 4
                            spacing: 2
                            Text {
                                text: qsTr("Show stop")
                                color: Theme.text
                                font.pixelSize: Theme.fontNormal
                                font.weight: Font.DemiBold
                            }
                            Text {
                                width: parent.width
                                text: qsTr("Saved with the show. Press the Pause key twice, or hold a SHOW button, a pad or the one of the phone a second, to put it; the same again takes it away. Strobes and lasers go dark and the heads stay where they are")
                                color: Theme.textFaint
                                font.pixelSize: Theme.fontSmall
                                wrapMode: Text.WordWrap
                            }
                        }
                        OptionRow {
                            label: qsTr("Fixtures")
                            hint: qsTr("Moving heads, scanners, PARs and washes, LED bars, blinders and dimmers at open white; never smoke, hazers nor fans. A generic dimmer only when its name (PAR, FRESNEL, FOCO…) or its icon in the plan says it is a light: video triggers and relays stay as they are")
                            ComboBox {
                                id: stopFixtures
                                Layout.preferredWidth: 200
                                readonly property var chosen: Core.safety.showStopGroups
                                model: [qsTr("Every light"), qsTr("These groups…")]
                                currentIndex: chosen.length > 0 ? 1 : 0
                                displayText: chosen.length > 0
                                             ? Core.patch.groups.filter(g => chosen.indexOf(g.id) >= 0).map(g => g.name).join(", ")
                                             : qsTr("Every light")
                                onActivated: (i) => {
                                    if (i === 0)
                                        Core.safety.showStopGroups = []
                                    else
                                        stopGroups.open()
                                    currentIndex = Qt.binding(() => chosen.length > 0 ? 1 : 0)
                                }
                                ToolTip.text: displayText
                                ToolTip.visible: hovered && chosen.length > 0
                            }
                        }
                        OptionRow {
                            label: qsTr("Level")
                            SpinBox {
                                from: 0; to: 100; stepSize: 10; editable: true
                                value: Core.safety.showStopLevel
                                textFromValue: (v) => v + " %"
                                valueFromText: (t) => parseInt(t)
                                onValueModified: Core.safety.showStopLevel = value
                            }
                        }

                        SectionTitle { id: autosaveTitle; text: qsTr("Autosave and unexpected closes") }
                        // (Parte 2 · 5, w5fix) the last autosave failed: the
                        // health pilot's line, here too (the switch alone
                        // looks fine)
                        RowLayout {
                            Layout.fillWidth: true
                            visible: page.autosaveProblem !== null
                            spacing: 8
                            IconLabel {
                                Layout.alignment: Qt.AlignTop
                                icon: Theme.iconWarning
                                size: 13
                                color: Theme.readableOn(Theme.warning, Theme.surface)
                            }
                            Text {
                                Layout.fillWidth: true
                                text: page.autosaveProblem ? page.autosaveProblem.text + " · " + page.autosaveProblem.detail : ""
                                color: Theme.readableOn(Theme.warning, Theme.surface)
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                                wrapMode: Text.WordWrap
                            }
                        }
                        OptionRow {
                            label: qsTr("Save a recovery copy")
                            hint: qsTr("A recovery copy of the changes, offered back after a crash. Only Save writes the show file: each Save keeps the file it replaces in «Previous versions» (and the one before the first save of each session as .bak).")
                            AppSwitch { checked: Core.settings.autosaveEnabled; onToggled: Core.settings.autosaveEnabled = checked }
                        }
                        OptionRow {
                            label: qsTr("Every (minutes)")
                            enabled: Core.settings.autosaveEnabled
                            SpinBox {
                                from: 1; to: 60; editable: true
                                value: Core.settings.autosaveMinutes
                                onValueModified: Core.settings.autosaveMinutes = value
                            }
                        }
                        // (Parte 2 · 2: the guardian reads it when the program ends by a fault)
                        OptionRow {
                            id: autosaveEnd
                            label: qsTr("Open the program again after a fault")
                            hint: qsTr("In a few seconds, at rest: nothing lights until you choose “Back to what was playing”. Not after a session of less than 60 s, nor twice in 10 minutes")
                            AppSwitch { checked: Core.startup.restartAfterFault; onToggled: Core.startup.restartAfterFault = checked }
                        }

                        // Parte 2 · 3a: each Save keeps the file it replaces in
                        // «Versiones» beside the show (Open ▾ › Previous versions);
                        // 3b: and copies the show into a second folder (below)
                        SectionTitle { id: versionsTitle; text: qsTr("Versions and second copy") }
                        OptionRow {
                            label: qsTr("Keep previous versions")
                            hint: qsTr("Each Save keeps the file it replaces in the folder «Versions» beside the show. Open them in Open ▾ › Previous versions")
                            AppSwitch { checked: Core.settings.versionsEnabled; onToggled: Core.settings.versionsEnabled = checked }
                        }
                        OptionRow {
                            label: qsTr("Keep the newest")
                            hint: qsTr("Versions of each show, 5 to 100")
                            enabled: Core.settings.versionsEnabled
                            SpinBox {
                                from: 5; to: 100; editable: true
                                value: Core.settings.versionsKeep
                                onValueModified: Core.settings.versionsKeep = value
                            }
                        }
                        OptionRow {
                            label: qsTr("…and the newest of each day, for (days)")
                            hint: qsTr("0 to 365 (0: only the newest). 50 at most per show, or the number above when it is higher; the others go to the Recycle Bin")
                            enabled: Core.settings.versionsEnabled
                            SpinBox {
                                from: 0; to: 365; editable: true
                                value: Core.settings.versionsDays
                                onValueModified: Core.settings.versionsDays = value
                            }
                        }
                        // (lowered: what the next Save of the show open takes away)
                        RowLayout {
                            Layout.fillWidth: true
                            visible: page.versionsRemoved > 0
                            spacing: 8
                            IconLabel { icon: Theme.iconWarning; size: 13; color: Theme.readableOn(Theme.warning, Theme.surface) }
                            Text {
                                Layout.fillWidth: true
                                text: qsTr("At the next Save, %n version(s) of “%1” will be removed", "", page.versionsRemoved)
                                      .arg(Core.versions.showName)
                                color: Theme.readableOn(Theme.warning, Theme.surface)
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                                wrapMode: Text.WordWrap
                            }
                        }

                        // Parte 2 · 3b (w6b): each Save also copies the show,
                        // one way, into a second folder (a USB stick, the
                        // backup laptop). What it says comes from Core.backup:
                        // this page never looks at that folder (a stick that
                        // hangs, a share asleep would stall the window). The
                        // pilot's «Abrir Opciones» lands here (reveal("backup"))
                        ColumnLayout {
                            id: backupSection
                            Layout.fillWidth: true
                            spacing: 12
                            Column {
                                Layout.fillWidth: true
                                Layout.topMargin: 4
                                spacing: 2
                                Text {
                                    text: qsTr("Second copy")
                                    color: Theme.text
                                    font.pixelSize: Theme.fontNormal
                                    font.weight: Font.DemiBold
                                }
                                Text {
                                    width: parent.width
                                    text: qsTr("Each Save also copies the show to another folder: a USB stick, or a shared folder of the backup laptop. It is a one-way copy: what changes there never comes back here, and a copy changed on another computer is kept aside, never written over. The previous versions stay on this computer")
                                    color: Theme.textFaint
                                    font.pixelSize: Theme.fontSmall
                                    wrapMode: Text.WordWrap
                                }
                            }
                            OptionRow {
                                label: qsTr("Also copy to another folder")
                                hint: qsTr("Into a folder named as the show's folder. It never holds the program up: when the folder isn't there or doesn't answer, the copy is made when it's back")
                                AppSwitch {
                                    checked: Core.settings.backupEnabled
                                    onToggled: {
                                        Core.settings.backupEnabled = checked
                                        // (w6fix: off, a refusal of before says nothing)
                                        if (!checked)
                                            page.backupRefusal = ""
                                        // (on, without a folder yet: which one)
                                        if (checked && Core.backup.folder.length === 0)
                                            backupFolderDialog.open()
                                    }
                                }
                            }
                            OptionRow {
                                label: qsTr("Folder of the copy")
                                // «E:\DTC (USB «KINGSTON»)»: where it was found
                                // last, else as chosen (no disk: Core.backup)
                                hint: Core.backup.folderLabel.length > 0 ? Core.backup.folderLabel : qsTr("None chosen")
                                enabled: Core.settings.backupEnabled
                                AppButton {
                                    text: qsTr("Choose…")
                                    iconGlyph: Theme.iconFolderOpen
                                    onClicked: backupFolderDialog.open()
                                }
                            }
                            // (refused: the folder of the show open, a versions folder)
                            RowLayout {
                                Layout.fillWidth: true
                                visible: Core.settings.backupEnabled && page.backupRefusal.length > 0
                                spacing: 8
                                IconLabel {
                                    Layout.alignment: Qt.AlignTop
                                    icon: Theme.iconWarning
                                    size: 13
                                    color: Theme.readableOn(Theme.warning, Theme.surface)
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: page.backupRefusal
                                    color: Theme.readableOn(Theme.warning, Theme.surface)
                                    font.pixelSize: Theme.fontSmall
                                    font.weight: Font.DemiBold
                                    wrapMode: Text.WordWrap
                                }
                            }
                            OptionRow {
                                label: qsTr("Also copy sounds, videos and pictures")
                                hint: qsTr("Those inside the show's folder, when they are missing there or have changed. In show mode only the show file: the rest with «Copy now» or when show mode ends")
                                enabled: Core.settings.backupEnabled
                                AppSwitch { checked: Core.settings.backupMedia; onToggled: Core.settings.backupMedia = checked }
                            }
                            // the state: the last copy, copying (%), waiting,
                            // failing, not answering; and «Copiar ahora».
                            // (w6fix) Always shown: switched off, «Desactivada»,
                            // greyed with its button
                            RowLayout {
                                Layout.fillWidth: true
                                enabled: Core.settings.backupEnabled
                                spacing: 8
                                IconLabel {
                                    Layout.alignment: Qt.AlignTop
                                    Layout.topMargin: 1
                                    icon: page.backupProblem || (page.backupState === "off" && Core.settings.backupEnabled)
                                          ? Theme.iconWarning
                                          : page.backupState === "ok" && Core.backup.lastCopy.show !== undefined ? Theme.iconCheck
                                          : Theme.iconCopy
                                    size: 13
                                    color: page.backupState === "off" && Core.settings.backupEnabled ? Theme.readableOn(Theme.warning, Theme.surface)
                                                                                                    : page.backupColor
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Text {
                                        Layout.fillWidth: true
                                        text: Core.backup.statusText
                                        color: page.backupState === "off" && Core.settings.backupEnabled ? Theme.readableOn(Theme.warning, Theme.surface)
                                                                                                        : page.backupColor
                                        font.pixelSize: Theme.fontSmall
                                        font.weight: page.backupProblem ? Font.DemiBold : Font.Normal
                                        wrapMode: Text.WordWrap
                                    }
                                    ProgressBar {
                                        Layout.fillWidth: true
                                        visible: page.backupState === "copying" && !Core.backup.notResponding
                                        value: Math.max(0, Core.backup.progress)
                                        indeterminate: Core.backup.progress < 0
                                    }
                                }
                                AppButton {
                                    Layout.alignment: Qt.AlignTop
                                    text: qsTr("Copy now")
                                    iconGlyph: Theme.iconCopy
                                    // (something to copy: what waits, or the show open)
                                    enabled: Core.backup.folder.length > 0 && page.backupState !== "inside"
                                             && page.backupState !== "copying"
                                             && (Core.backup.pending > 0 || Core.fileName.length > 0)
                                    onClicked: Core.backup.copyNow()
                                }
                            }
                            // what doesn't go with it: the files of the show
                            // elsewhere, and the SHOW's pictures (kept by their
                            // whole path)
                            RowLayout {
                                id: backupOutside
                                readonly property var files: Core.backup.outsideFiles.files || []
                                Layout.fillWidth: true
                                visible: Core.settings.backupEnabled && files.length > 0
                                spacing: 8
                                IconLabel {
                                    Layout.alignment: Qt.AlignTop
                                    Layout.topMargin: 1
                                    icon: Theme.iconWarning
                                    size: 13
                                    color: Theme.readableOn(Theme.warning, Theme.surface)
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("%n file(s) of the show are outside its folder and aren't copied: %1", "", backupOutside.files.length)
                                          .arg(page.someNames(backupOutside.files))
                                    color: Theme.textDim
                                    font.pixelSize: Theme.fontSmall
                                    wrapMode: Text.WordWrap
                                }
                            }
                            RowLayout {
                                id: backupPictures
                                readonly property var files: Core.backup.outsideFiles.pictures || []
                                Layout.fillWidth: true
                                visible: Core.settings.backupEnabled && files.length > 0
                                spacing: 8
                                IconLabel {
                                    Layout.alignment: Qt.AlignTop
                                    Layout.topMargin: 1
                                    icon: Theme.iconWarning
                                    size: 13
                                    color: Theme.readableOn(Theme.warning, Theme.surface)
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: qsTr("The SHOW keeps its pictures by their whole path: they won't be seen on another computer if the folder changes (%1)")
                                          .arg(page.someNames(backupPictures.files))
                                    color: Theme.textDim
                                    font.pixelSize: Theme.fontSmall
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }

                        SectionTitle { text: qsTr("Playback") }
                        OptionRow {
                            label: qsTr("Default priority of new scenes")
                            hint: qsTr("0 to 10. When two scenes control the same channel, the higher priority wins.")
                            SpinBox {
                                from: 0; to: 10; editable: true
                                value: Core.settings.defaultPriority
                                onValueModified: Core.settings.defaultPriority = value
                            }
                        }
                        // live edit settings
                        OptionRow {
                            label: qsTr("Priority of the live edits")
                            hint: qsTr("What you set in Program wins over the scenes of this priority and below. 10: over every scene.")
                            SpinBox {
                                from: 0; to: 10; editable: true
                                value: Core.settings.liveEditPriority
                                onValueModified: Core.settings.liveEditPriority = value
                            }
                        }
                        OptionRow {
                            label: qsTr("When a scene starts, the live edits")
                            ComboBox {
                                Layout.preferredWidth: 300
                                readonly property var modes: ["channels", "keep", "all"]
                                model: [qsTr("Give the scene its channels back"), qsTr("Always stay"), qsTr("Are all reset")]
                                currentIndex: Math.max(0, modes.indexOf(Core.settings.liveEditRelease))
                                onActivated: (i) => Core.settings.liveEditRelease = modes[i]
                            }
                        }
                        OptionRow {
                            label: qsTr("Grand master acts on")
                            ComboBox {
                                Layout.preferredWidth: 200
                                model: [qsTr("Intensity channels"), qsTr("All channels")]
                                currentIndex: Core.settings.grandMasterIntensityOnly ? 0 : 1
                                onActivated: (i) => Core.settings.grandMasterIntensityOnly = (i === 0)
                            }
                        }

                        // the input Pulse listens to (one that was chosen and
                        // is not plugged in now stays in the list)
                        SectionTitle { text: qsTr("Audio") }
                        OptionRow {
                            label: qsTr("Audio input")
                            hint: qsTr("The microphone or line input of Pulse and of the audio matrices")
                            ComboBox {
                                Layout.preferredWidth: 300
                                readonly property var available: Core.drive.audioInputs()
                                readonly property string saved: Core.settings.audioInput
                                readonly property var inputs: saved.length > 0 && available.indexOf(saved) < 0 ? available.concat([saved]) : available
                                model: [qsTr("System default")].concat(inputs.map(n => available.indexOf(n) < 0 ? qsTr("%1 (not connected)").arg(n) : n))
                                currentIndex: saved.length > 0 ? inputs.indexOf(saved) + 1 : 0
                                onActivated: (i) => Core.settings.audioInput = (i === 0 ? "" : inputs[i - 1])
                            }
                        }
                        OptionRow {
                            label: qsTr("LTC timecode")
                            hint: qsTr("The Timecode cuelists follow the LTC that comes in on the audio input")
                            AppSwitch { checked: Core.timecode.ltc; onToggled: Core.timecode.ltc = checked }
                        }
                        OptionRow {
                            label: qsTr("Tempo of the show")
                            hint: Core.tempo.status
                            ComboBox {
                                Layout.preferredWidth: 300
                                readonly property var choices: Core.tempo.sources()
                                model: choices.map(c => c.name)
                                currentIndex: choices.findIndex(c => c.id === Core.tempo.source)
                                onActivated: (i) => Core.tempo.source = choices[i].id
                            }
                        }

                        SectionTitle { text: qsTr("Recent shows") }
                        Repeater {
                            model: Core.settings.recentShows
                            delegate: AbstractButton {
                                id: recentShow
                                required property string modelData
                                required property int index
                                objectName: "recentShow" + index
                                Layout.fillWidth: true
                                enabled: Core.settings.lockedScreens.indexOf("setup") < 0
                                focusPolicy: Qt.NoFocus
                                hoverEnabled: true
                                text: modelData
                                contentItem: Text {
                                    text: recentShow.text
                                    color: recentShow.hovered ? Theme.accent : Theme.textDim
                                    elide: Text.ElideMiddle
                                    font.pixelSize: Theme.fontSmall
                                    font.underline: recentShow.hovered
                                }
                                HoverHandler { cursorShape: Qt.PointingHandCursor }
                                onClicked: page.showWanted(modelData)
                            }
                        }
                        AppButton {
                            text: qsTr("Clear list")
                            flat: true
                            enabled: Core.settings.recentShows.length > 0
                            onClicked: Core.settings.clearRecentShows()
                        }
                    }
                }

                // right column: fixture library + about
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    spacing: 12

                    // the remote control: the SHOW on a phone or a tablet
                    Panel {
                        id: remotePanel
                        Layout.fillWidth: true
                        Layout.preferredHeight: remoteColumn.implicitHeight + 24

                        /** The address clicked for the QR code (it follows it when the list changes) */
                        property string qrPicked: ""
                        /** The address the QR code shows: the one clicked, or the
                         *  first IP address (one that works on every phone) */
                        readonly property int qrIndex: {
                            const addresses = Core.remote.addresses
                            const picked = addresses.findIndex((a) => a.url === qrPicked)
                            if (picked >= 0)
                                return picked
                            return Math.max(0, addresses.findIndex((a) => a.kind !== "name"))
                        }
                        readonly property string qrAddress: qrIndex < Core.remote.addresses.length
                                                            ? Core.remote.addresses[qrIndex].url : ""
                        /** What the code carries: the address and the PIN, when there is one */
                        readonly property string qrText: {
                            // (read here: it follows the PIN too, which goes in the code)
                            void Core.remote.pin
                            return qrAddress.length ? Core.remote.shareUrl(qrAddress, qrPin) : ""
                        }
                        /** The profiles that let somebody in, the PIN chosen
                         *  for the code and whose it is (-1: the whole remote) */
                        readonly property var qrProfiles: Core.remote.profiles.filter(p => p.pin !== "")
                        property string qrChosen: ""
                        readonly property int qrProfile: qrProfiles.findIndex(p => p.pin === qrChosen)
                        readonly property string qrPin: qrProfile >= 0 ? qrChosen : ""

                        // (Parte 2 · 5, w5fix) flashing for the health pilot
                        // (reveal())
                        Rectangle {
                            anchors { fill: parent; margins: 4 }
                            radius: Theme.radiusSmall
                            visible: page.flashLit && page.flashSection === "remote"
                            color: Qt.alpha(Theme.warning, 0.28)
                            border.color: Theme.warning
                        }

                        ColumnLayout {
                            id: remoteColumn
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                            spacing: 12

                            SectionTitle { text: qsTr("Remote control") }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: qsTr("Play the SHOW pages from a phone or a tablet on the same network (Wi-Fi): open the address below in its browser. Nothing to install.")
                                color: Theme.text
                            }
                            OptionRow {
                                label: qsTr("Remote control on")
                                AppSwitch { checked: Core.remote.enabled; onToggled: Core.remote.enabled = checked }
                            }
                            OptionRow {
                                label: qsTr("Port")
                                hint: qsTr("Change it if another program uses it")
                                SpinBox {
                                    from: 1024; to: 65535
                                    editable: true
                                    value: Core.remote.port
                                    textFromValue: (v) => String(v)
                                    valueFromText: (t) => parseInt(t)
                                    onValueModified: Core.remote.port = value
                                }
                            }
                            OptionRow {
                                label: qsTr("PIN")
                                hint: qsTr("Asked once on each device. Empty: anyone on the network can use it")
                                TextField {
                                    Layout.preferredWidth: 120
                                    color: Theme.text
                                    text: Core.remote.pin
                                    inputMethodHints: Qt.ImhDigitsOnly
                                    placeholderText: qsTr("None")
                                    onEditingFinished: Core.remote.pin = text
                                }
                            }
                            OptionRow {
                                label: qsTr("Page to focus the lights")
                                hint: qsTr("One more page on the phone: pick a fixture by its number or a group, move it, highlight it and update its position palette from the stage. It moves the same selection as Program")
                                AppSwitch {
                                    objectName: "remoteFocus"
                                    checked: Core.remote.focusPage
                                    onToggled: Core.remote.focusPage = checked
                                }
                            }
                            // more PINs, each with a part of the remote
                            OptionRow {
                                label: qsTr("Profiles")
                                hint: qsTr("Another PIN for each person: only the SHOW pages you choose, to see them or to touch them too. The PIN above opens everything; with none there, only the profiles get in")
                                AppButton {
                                    objectName: "addProfile"
                                    text: qsTr("Add a profile")
                                    iconGlyph: Theme.iconPlus
                                    onClicked: {
                                        commitEdits()
                                        Core.remote.profiles = Core.remote.profiles.concat([{ name: "", pin: "", touch: true, pages: [] }])
                                    }
                                }
                            }
                            Repeater {
                                // (their count: the field being typed in stays)
                                model: Core.remote.profiles.length
                                RemoteProfile { Layout.fillWidth: true }
                            }
                            // the name the phones open, whatever the address of
                            // the computer: <name>.local
                            OptionRow {
                                label: qsTr("Name on the network")
                                hint: {
                                    const name = Core.remote.name
                                    if (name.length === 0)
                                        return qsTr("Empty: phones use the addresses below")
                                    // (no name on the network: the red line below says why)
                                    if (Core.remote.discoveryError.length > 0)
                                        return ""
                                    const wanted = name + ".local"
                                    const host = Core.remote.hostName
                                    // (another computer had it: this one took name-2…)
                                    if (host.length > 0 && host !== wanted)
                                        return qsTr("%1 is used by another computer: this one is %2").arg(wanted).arg(host)
                                    const named = Core.remote.addresses.find((a) => a.kind === "name")
                                    const where = named ? named.url.replace("http://", "").replace(/\/$/, "")
                                                        : wanted + ":" + Core.remote.port
                                    return qsTr("Phones open it as %1, also when the address of this computer changes (iPhone, iPad and recent Android phones)").arg(where)
                                }
                                TextField {
                                    Layout.preferredWidth: 180
                                    color: Theme.text
                                    text: Core.remote.name
                                    placeholderText: qsTr("None")
                                    validator: RegularExpressionValidator { regularExpression: /[A-Za-z0-9 _-]{0,63}/ }
                                    onEditingFinished: {
                                        Core.remote.name = text
                                        // (as it is kept: "DMX Total" is dmx-total)
                                        text = Qt.binding(() => Core.remote.name)
                                    }
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: Core.remote.lastError.length > 0
                                wrapMode: Text.WordWrap
                                text: Core.remote.lastError
                                color: Theme.danger
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: Core.remote.discoveryError.length > 0
                                wrapMode: Text.WordWrap
                                text: Core.remote.discoveryError
                                color: Theme.danger
                            }
                            // where to open it: each address with its network
                            // ("Wi-Fi", "Ethernet 2"), the best first. A click
                            // shows its QR code (the one shown has an edge)
                            Repeater {
                                model: Core.remote.addresses
                                delegate: Rectangle {
                                    id: addressRow
                                    required property var modelData
                                    required property int index
                                    Layout.fillWidth: true
                                    implicitHeight: addressLine.implicitHeight + 6
                                    radius: Theme.radiusSmall
                                    color: "transparent"
                                    border.color: index === remotePanel.qrIndex ? Theme.accent : "transparent"

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: remotePanel.qrPicked = addressRow.modelData.url
                                    }
                                    RowLayout {
                                        id: addressLine
                                        anchors { left: parent.left; right: parent.right; leftMargin: 3; rightMargin: 3
                                                  verticalCenter: parent.verticalCenter }
                                        spacing: 8
                                        // (one width for all: the addresses in a column)
                                        Rectangle {
                                            Layout.preferredWidth: 150
                                            Layout.preferredHeight: 22
                                            radius: Theme.radiusSmall
                                            color: Theme.surfaceRaised
                                            border.color: Theme.border
                                            Text {
                                                anchors { fill: parent; leftMargin: 8; rightMargin: 8 }
                                                verticalAlignment: Text.AlignVCenter
                                                text: addressRow.modelData.label
                                                color: Theme.textDim
                                                font.pixelSize: Theme.fontSmall
                                                elide: Text.ElideRight
                                            }
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: addressRow.modelData.url
                                            color: Theme.accent
                                            font.family: Theme.monoFamily
                                            font.pixelSize: Theme.fontLarge
                                            elide: Text.ElideRight
                                        }
                                        AppButton {
                                            iconGlyph: Theme.iconQrcode
                                            flat: true
                                            implicitHeight: 28
                                            ToolTip.text: qsTr("Show its QR code"); ToolTip.visible: hovered
                                            onClicked: remotePanel.qrPicked = addressRow.modelData.url
                                        }
                                        AppButton {
                                            iconGlyph: Theme.iconCopy
                                            flat: true
                                            implicitHeight: 28
                                            ToolTip.text: qsTr("Copy"); ToolTip.visible: hovered
                                            onClicked: Core.copyToClipboard(addressRow.modelData.url)
                                        }
                                    }
                                }
                            }
                            // its QR code: the phone opens it with the camera
                            RowLayout {
                                Layout.fillWidth: true
                                visible: Core.remote.running && Core.remote.onNetwork
                                spacing: 14
                                QrCode {
                                    Layout.preferredWidth: 168
                                    Layout.preferredHeight: 168
                                    Layout.alignment: Qt.AlignTop
                                    text: remotePanel.qrText
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.alignment: Qt.AlignTop
                                    spacing: 8
                                    Text {
                                        Layout.fillWidth: true
                                        wrapMode: Text.WordWrap
                                        text: qsTr("Scan it with the camera of the phone or the tablet to open the remote control. It must be on the same Wi-Fi network.")
                                        color: Theme.text
                                    }
                                    // who scans it: the PIN the code carries
                                    ComboBox {
                                        id: qrFor
                                        Layout.fillWidth: true
                                        Layout.maximumWidth: 260
                                        visible: remotePanel.qrProfiles.length > 0
                                        model: [qsTr("The whole remote control")].concat(remotePanel.qrProfiles.map(p => p.name || p.pin))
                                        currentIndex: remotePanel.qrProfile + 1
                                        onModelChanged: currentIndex = Qt.binding(() => remotePanel.qrProfile + 1)
                                        onActivated: (i) => remotePanel.qrChosen = i > 0 ? remotePanel.qrProfiles[i - 1].pin : ""
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        visible: remotePanel.qrText.indexOf("#pin=") > 0
                                        wrapMode: Text.WordWrap
                                        text: qsTr("The PIN goes in the code: whoever scans it gets in without typing it")
                                        color: Theme.textDim
                                        font.pixelSize: Theme.fontSmall
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: remotePanel.qrAddress
                                        color: Theme.accent
                                        font.family: Theme.monoFamily
                                        elide: Text.ElideRight
                                    }
                                    AppButton {
                                        text: qsTr("Bigger")
                                        iconGlyph: Theme.iconExpand
                                        onClicked: qrPopup.open()
                                    }
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                visible: Core.remote.running && !Core.remote.onNetwork
                                wrapMode: Text.WordWrap
                                text: qsTr("This computer isn't on any network: connect it to the Wi-Fi of the phones")
                                color: Theme.warning
                            }
                            Text {
                                visible: Core.remote.running
                                text: qsTr("%n device(s) connected", "", Core.remote.clients)
                                color: Core.remote.clients > 0 ? Theme.success : Theme.textDim
                            }
                        }

                        // the QR code big, to scan from a couple of metres
                        Popup {
                            id: qrPopup
                            parent: Overlay.overlay
                            anchors.centerIn: parent
                            modal: true
                            padding: 18
                            // (closed when there is no address any more: switched off, no network)
                            readonly property bool hasCode: remotePanel.qrText.length > 0
                            onHasCodeChanged: if (!hasCode) close()

                            background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

                            contentItem: ColumnLayout {
                                spacing: 12
                                QrCode {
                                    Layout.preferredWidth: 360
                                    Layout.preferredHeight: 360
                                    Layout.alignment: Qt.AlignHCenter
                                    text: remotePanel.qrText
                                }
                                // (whose it is: this one is shown to people)
                                Text {
                                    Layout.alignment: Qt.AlignHCenter
                                    visible: qrFor.visible
                                    text: qrFor.displayText
                                    color: Theme.text
                                    font.weight: Font.Bold
                                }
                                Text {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: remotePanel.qrAddress
                                    color: Theme.text
                                    font.family: Theme.monoFamily
                                    font.pixelSize: Theme.fontTitle
                                }
                                AppButton {
                                    Layout.alignment: Qt.AlignRight
                                    text: qsTr("Close")
                                    onClicked: qrPopup.close()
                                }
                            }
                        }
                    }

                    // «Visualizador 3D»: its program (the installed one, or one
                    // chosen) and the link (Core.visualizer)
                    Panel {
                        Layout.fillWidth: true
                        Layout.preferredHeight: visualizerColumn.implicitHeight + 24

                        ColumnLayout {
                            id: visualizerColumn
                            readonly property string linkState: Core.visualizer.state
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                            spacing: 12

                            SectionTitle { text: qsTr("3D visualizer") }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: qsTr("See the show in 3D while you program or play it. The 3D visualizer is a program of its own: the cube button of the top bar opens it with this show and sends it the DMX output of this computer, as sACN that never leaves this computer (universe 1 is sACN 1).")
                                color: Theme.text
                            }
                            OptionRow {
                                label: qsTr("Program")
                                // (never its path: the folder of the program is
                                // not a text of this program)
                                hint: Core.visualizer.chosenProgram !== "" && Core.visualizer.program !== Core.visualizer.chosenProgram
                                      ? qsTr("The program chosen is not there any more")
                                      : Core.visualizer.chosenProgram !== "" ? qsTr("Chosen by hand")
                                      : Core.visualizer.program !== "" ? qsTr("Installed on this computer")
                                      : qsTr("Not installed on this computer")
                                AppButton {
                                    text: qsTr("Use the installed one")
                                    visible: Core.visualizer.chosenProgram !== "" && Core.visualizer.installedProgram !== ""
                                    onClicked: Core.visualizer.chooseProgram("")
                                }
                                AppButton {
                                    text: qsTr("Choose…")
                                    onClicked: {
                                        visualizerDialog.currentFolder = Core.visualizer.programFolder
                                        visualizerDialog.open()
                                    }
                                }
                            }
                            OptionRow {
                                label: qsTr("State")
                                hint: visualizerColumn.linkState === "linked" ? qsTr("Connected: it gets %n universe(s)", "", Core.visualizer.universes)
                                      : visualizerColumn.linkState === "starting" ? qsTr("Starting…")
                                      : visualizerColumn.linkState === "lost" ? qsTr("The connection was lost: trying again…")
                                      : qsTr("Not connected")
                                AppButton {
                                    visible: visualizerColumn.linkState === "off"
                                    enabled: Core.visualizer.available
                                    text: qsTr("Open the 3D visualizer")
                                    iconGlyph: Theme.iconCube
                                    onClicked: Core.visualizer.open()
                                }
                                AppButton {
                                    visible: visualizerColumn.linkState !== "off"
                                    text: qsTr("Disconnect")
                                    onClicked: Core.visualizer.unlink()
                                }
                            }
                        }
                    }

                    Panel {
                        Layout.fillWidth: true
                        Layout.preferredHeight: libColumn.implicitHeight + 24

                        ColumnLayout {
                            id: libColumn
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                            spacing: 12

                            SectionTitle { text: qsTr("Fixture library") }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: qsTr("%1 fixture definitions available: the built-in library, the generic fixtures and your own.").arg(Core.library.definitionsCount)
                                color: Theme.text
                            }
                            // Parte 2 · 1: the fixture types of the open show that
                            // aren't simply those of the library (the dialog of
                            // the chip of the Patch)
                            OptionRow {
                                readonly property var report: Core.showFixtures
                                visible: report.count > 0
                                label: qsTr("Fixtures of the open show")
                                hint: [report.missingCount > 0 ? qsTr("%n fixture(s) without their definition", "", report.missingCount) : "",
                                       report.carried.length > 0 ? qsTr("%n type(s) that aren't in your library", "", report.carried.length) : "",
                                       report.conflicts.length > 0 ? qsTr("%n type(s) with another version in your library", "", report.conflicts.length) : ""]
                                      .filter(t => t.length > 0).join(" · ")
                                AppButton {
                                    text: qsTr("See…")
                                    iconGlyph: Theme.iconList
                                    primary: Core.showFixtures.missingCount > 0
                                    onClicked: page.showFixturesWanted()
                                }
                            }

                            // downloaded: when, and whether it has new fixtures since
                            // (an update keeps your own fixtures, and the ones
                            // it doesn't have any more)
                            OptionRow {
                                label: qsTr("Open Fixture Library")
                                hint: !Core.library.openFixtureLibraryInstalled
                                      ? qsTr("Thousands of extra fixtures from open-fixture-library.org (MIT license). Needs internet.")
                                      : qsTr("%n fixture(s), downloaded on %1.", "", Core.library.oflCount)
                                            .arg(Core.library.oflDownloaded.toLocaleDateString(Qt.locale(), Locale.ShortFormat))
                                        + " " + (Core.library.oflUpdateAvailable ? qsTr("There are new or improved fixtures: update it.")
                                                                                 : qsTr("Updating it keeps your own fixtures."))
                                AppButton {
                                    text: Core.library.downloading ? qsTr("Cancel")
                                          : Core.library.openFixtureLibraryInstalled ? qsTr("Update") : qsTr("Download")
                                    iconGlyph: Core.library.downloading ? Theme.iconClose
                                               : Core.library.openFixtureLibraryInstalled ? Theme.iconRefresh : Theme.iconDownload
                                    primary: !Core.library.downloading && (!Core.library.openFixtureLibraryInstalled || Core.library.oflUpdateAvailable)
                                    onClicked: Core.library.downloading ? Core.library.cancelDownload()
                                                                        : Core.library.downloadOpenFixtureLibrary()
                                }
                            }
                            ProgressBar {
                                Layout.fillWidth: true
                                visible: Core.library.downloading
                                value: Core.library.downloadProgress
                                indeterminate: Core.library.downloadProgress <= 0
                            }

                            OptionRow {
                                label: qsTr("Import fixture files")
                                hint: qsTr(".qxf definitions (QLC+ format), .gdtf files, or a .zip with them")
                                AppButton { text: qsTr("Import…"); iconGlyph: Theme.iconImport; onClicked: importDialog.start() }
                            }
                            OptionRow {
                                label: qsTr("GDTF fixtures")
                                hint: qsTr("The open format the manufacturers publish on GDTF-Share: search and download them with your free account, or import .gdtf files, folders of them or the .zip of its bulk download. %n GDTF fixture(s) in the library.", "", Core.library.gdtfCount)
                                // its browser (the website is in it)
                                AppButton {
                                    text: qsTr("GDTF-Share…")
                                    iconGlyph: Theme.iconSearch
                                    onClicked: shareDialog.open()
                                }
                                AppButton {
                                    text: Core.library.importing ? qsTr("Stop") : qsTr("Import GDTF…")
                                    iconGlyph: Core.library.importing ? Theme.iconClose : Theme.iconImport
                                    onClicked: Core.library.importing ? Core.library.cancelImport() : gdtfDialog.start()
                                }
                            }
                            // the .gdtf kept of the downloads, with the fixes of this version
                            // (a row of its own: the one above has its buttons)
                            OptionRow {
                                visible: Core.library.share.originalsCount > 0
                                label: qsTr("Fixtures downloaded from GDTF-Share")
                                hint: qsTr("Convert the fixtures downloaded from GDTF-Share again with this version of the program")
                                AppButton {
                                    text: qsTr("Convert again")
                                    iconGlyph: Theme.iconRefresh
                                    enabled: !Core.library.importing
                                    onClicked: Core.library.reconvertShareDownloads()
                                }
                            }
                            // the fixtures whose fixture type has a newer revision on GDTF-Share
                            // (a row of its own: the one above has its buttons)
                            OptionRow {
                                visible: Core.library.share.updatesCount > 0
                                label: qsTr("Newer revisions on GDTF-Share")
                                hint: qsTr("%n fixture(s) of the library have a newer revision. Update shows them in GDTF-Share, where “Update all” downloads and converts them: the fixtures patched with them get it.",
                                           "", Core.library.share.updatesCount)
                                AppButton {
                                    text: qsTr("Update")
                                    iconGlyph: Theme.iconDownload
                                    primary: true
                                    onClicked: shareDialog.openUpdates()
                                }
                            }
                            // (and the download of the newer revisions, before they are converted)
                            ProgressBar {
                                readonly property bool downloading: Core.library.share.state === GdtfShare.Downloading
                                Layout.fillWidth: true
                                visible: Core.library.importing || downloading
                                value: downloading ? Core.library.share.progress : Core.library.importProgress
                                indeterminate: value <= 0
                            }
                            Text {
                                Layout.fillWidth: true
                                readonly property bool failed: Core.library.share.error.length > 0 && !Core.library.share.busy
                                visible: text.length > 0
                                wrapMode: Text.WordWrap
                                text: failed ? Core.library.share.error
                                             : Core.library.share.state === GdtfShare.Downloading ? Core.library.share.notice : ""
                                color: failed ? Theme.warning : Theme.textDim
                                font.pixelSize: Theme.fontSmall
                            }
                            OptionRow {
                                label: qsTr("Import my QLC+ fixtures")
                                hint: qsTr("Copies the fixtures you created in QLC+")
                                AppButton { text: qsTr("Import"); onClicked: Core.library.importFromQlcPlus() }
                            }
                            OptionRow {
                                label: qsTr("User fixtures folder")
                                AppButton { text: qsTr("Open folder"); iconGlyph: Theme.iconFolder; onClicked: Core.library.openUserFolder() }
                            }

                            Text {
                                Layout.fillWidth: true
                                visible: Core.library.status.length > 0
                                wrapMode: Text.WordWrap
                                text: Core.library.status
                                color: Theme.accent
                            }
                            // the fixtures the last update of the Open Fixture Library brought
                            Text {
                                Layout.fillWidth: true
                                visible: Core.library.oflNewFixtures.length > 0 && !Core.library.downloading
                                wrapMode: Text.WordWrap
                                text: qsTr("New: %1").arg(Core.library.oflNewFixtures.slice(0, 8).join(", "))
                                      + (Core.library.oflNewFixtures.length > 8 ? " " + qsTr("…and %n more", "", Core.library.oflNewFixtures.length - 8) : "")
                                color: Theme.textDim
                                font.pixelSize: Theme.fontSmall
                            }
                            // the GDTF files that couldn't be read, and why
                            Text {
                                Layout.fillWidth: true
                                visible: Core.library.importErrors.length > 0 && !Core.library.importing
                                wrapMode: Text.WordWrap
                                text: Core.library.importErrors.slice(0, 5).join("\n")
                                      + (Core.library.importErrors.length > 5 ? "\n" + qsTr("…and %n more", "", Core.library.importErrors.length - 5) : "")
                                color: Theme.warning
                                font.pixelSize: Theme.fontSmall
                            }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: qsTr("Libraries of other programs in closed or encrypted formats can't be imported. Most fixtures exist in the Open Fixture Library or on GDTF-Share; missing ones can be made on the Fixtures page.")
                                color: Theme.textFaint
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }

                    // the manual and the first steps guide
                    Panel {
                        Layout.fillWidth: true
                        Layout.preferredHeight: helpColumn.implicitHeight + 24

                        ColumnLayout {
                            id: helpColumn
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                            spacing: 12

                            SectionTitle { text: qsTr("Help") }
                            OptionRow {
                                label: qsTr("Manual")
                                hint: qsTr("Every page of the program, with pictures. F12 or «?» open it on the page you are on")
                                AppButton { text: qsTr("Open the manual"); onClicked: page.manualWanted() }
                            }
                            OptionRow {
                                label: qsTr("First steps guide")
                                hint: qsTr("Five steps to light a stage, with a practice show")
                                AppButton { text: qsTr("Start the guide"); onClicked: page.guideWanted() }
                            }
                            OptionRow {
                                label: qsTr("Example shows")
                                hint: qsTr("Shows ready to open, in the ▾ menu next to Open: a small gig, a concert with moving heads, a venue with playbacks")
                            }
                            // (Parte 2 · 2: nothing is ever sent)
                            OptionRow {
                                label: qsTr("Report a fault")
                                hint: qsTr("Prepares a text for GitHub with the version, Windows, the interfaces and the end of the log. Nothing is sent.")
                                AppButton { text: qsTr("Report a fault…"); onClicked: page.crashReportWanted() }
                            }
                            OptionRow {
                                label: qsTr("Session logs")
                                hint: qsTr("What each session did, for whoever fixes a fault: the last 20 sessions (60 days at most), on this computer only")
                                AppButton {
                                    text: qsTr("Open the folder")
                                    iconGlyph: Theme.iconFolderOpen
                                    onClicked: Qt.openUrlExternally(Core.localFileUrl(Core.startup.logsFolder))
                                }
                            }
                        }
                    }

                    // the new versions, from the releases on GitHub
                    Panel {
                        Layout.fillWidth: true
                        Layout.preferredHeight: updatesColumn.implicitHeight + 24

                        ColumnLayout {
                            id: updatesColumn
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                            spacing: 12

                            readonly property int phase: Core.updates.state

                            SectionTitle { text: qsTr("Updates") }
                            OptionRow {
                                label: qsTr("Check for updates at startup")
                                hint: qsTr("Once a day, on GitHub: the program, and the new fixtures of the Open Fixture Library if you downloaded it; on GDTF-Share, newer revisions of the fixtures you downloaded from it, if you saved your account. Nothing is downloaded or installed without asking you.")
                                AppSwitch { checked: Core.updates.autoCheck; onToggled: Core.updates.autoCheck = checked }
                            }
                            OptionRow {
                                label: qsTr("Include test versions")
                                hint: qsTr("Pre-releases: the new features earlier, less tested")
                                AppSwitch { checked: Core.updates.prereleases; onToggled: Core.updates.prereleases = checked }
                            }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: {
                                    const v = Core.updates.latestVersion
                                    switch (updatesColumn.phase) {
                                    case UpdateChecker.Checking:
                                        return qsTr("Checking for updates…")
                                    case UpdateChecker.UpToDate:
                                        return qsTr("You have the latest version (%1).").arg(Core.updates.currentVersion)
                                    case UpdateChecker.Available:
                                        return Core.updates.installable ? qsTr("Version %1 is out.").arg(v)
                                                                        : qsTr("Version %1 is out. Its installer has no SHA-256 digest to check it: download it from its page.").arg(v)
                                    case UpdateChecker.Downloading:
                                        return qsTr("Downloading version %1… %2 %").arg(v).arg(Math.round(Core.updates.progress * 100))
                                    case UpdateChecker.Ready:
                                        return Core.updates.installOnExit ? qsTr("Version %1 will be installed when the program closes.").arg(v)
                                                                          : qsTr("Version %1 is downloaded and checked, ready to install.").arg(v)
                                    case UpdateChecker.Failed:
                                        return Core.updates.error
                                    default:
                                        return Core.updates.lastCheck.length > 0 ? qsTr("Version %1. Last check: %2.").arg(Core.updates.currentVersion).arg(Core.updates.lastCheck)
                                                                                 : qsTr("Version %1.").arg(Core.updates.currentVersion)
                                    }
                                }
                                color: updatesColumn.phase === UpdateChecker.Failed ? Theme.warning : Theme.text
                            }
                            Flow {
                                Layout.fillWidth: true
                                spacing: 8
                                AppButton {
                                    visible: updatesColumn.phase !== UpdateChecker.Downloading && updatesColumn.phase !== UpdateChecker.Ready
                                    enabled: updatesColumn.phase !== UpdateChecker.Checking
                                    text: qsTr("Check for updates")
                                    iconGlyph: Theme.iconRefresh
                                    onClicked: {
                                        Core.updates.check(true)
                                        if (Core.library.openFixtureLibraryInstalled)
                                            Core.library.checkOpenFixtureLibrary(true)
                                    }
                                }
                                AppButton {
                                    visible: Core.updates.latestVersion.length > 0
                                    text: qsTr("What's new")
                                    onClicked: optionsNotes.open()
                                }
                                AppButton {
                                    visible: (updatesColumn.phase === UpdateChecker.Available || updatesColumn.phase === UpdateChecker.Failed) && Core.updates.installable
                                    text: qsTr("Download and install")
                                    iconGlyph: Theme.iconDownload
                                    primary: true
                                    onClicked: Core.updates.download()
                                }
                                AppButton {
                                    visible: updatesColumn.phase === UpdateChecker.Ready
                                    text: qsTr("Install now")
                                    primary: true
                                    onClicked: page.installUpdate()
                                }
                                AppButton {
                                    visible: updatesColumn.phase === UpdateChecker.Ready
                                    text: Core.updates.installOnExit ? qsTr("Not when closing") : qsTr("When closing")
                                    onClicked: Core.updates.setInstallOnExit(!Core.updates.installOnExit)
                                }
                                AppButton {
                                    visible: Core.updates.pageUrl.length > 0
                                    text: qsTr("Open on GitHub")
                                    iconGlyph: Theme.iconLink
                                    flat: true
                                    onClicked: Core.updates.openPage()
                                }
                            }
                        }
                    }

                    Panel {
                        Layout.fillWidth: true
                        Layout.preferredHeight: aboutColumn.implicitHeight + 24

                        ColumnLayout {
                            id: aboutColumn
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
                            spacing: 8

                            SectionTitle { text: qsTr("About") }
                            RowLayout {
                                spacing: 12
                                Image {
                                    Layout.preferredWidth: 48
                                    Layout.preferredHeight: 48
                                    source: "qrc:/icons/dtc-128.png"
                                    sourceSize: Qt.size(96, 96)
                                    smooth: true
                                    mipmap: true
                                }
                                Text {
                                    text: Core.appName + " " + Core.appVersion
                                    color: Theme.text
                                    font.pixelSize: Theme.fontLarge
                                    font.weight: Font.Bold
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: qsTr("Free and open source software, under the Apache 2.0 license. Based on Q Light Controller Plus by Massimo Callegari, Heikki Junnila and the QLC+ contributors. Extra fixtures from the Open Fixture Library.")
                                color: Theme.textDim
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }
                }
            }
        }
    }

    LockDialog { id: optionsLock }
    ReleaseNotes { id: optionsNotes }
}
