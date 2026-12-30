/*
  DMX Total Control
  ShowFixturesDialog.qml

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

/**
 * «Fixtures de este show» (Parte 2 · 1): the fixture types of the open show
 * that aren't simply those of the library of this computer
 * (Core.showFixtures), in three sections, each only when it has rows:
 * - the fixtures whose definition is missing (stand-ins): why, and where to
 *   find it (GDTF-Share with its model typed in, an import of files);
 * - the types the show brought that the library lacks: «Añadir a mi
 *   biblioteca», or «Ahora no» (said once on this computer, per type);
 * - the types whose version in the library has other channels: the show
 *   uses its own, «Usar la de mi biblioteca» after a question.
 * It never opens by itself: the chip of the Patch, Options › Fixture library
 * and the check of the setup open it (Main.qml showShowFixtures()). Esc
 * closes it (a setup dialog): its content takes the key before the Esc of
 * the window (Stop all) does; the next Esc stops all.
 */
Popup {
    id: dialog

    /** What happened, for a toast */
    signal message(string text, bool isError)

    readonly property var report: Core.showFixtures
    /** The fixtures without their definition when it opened: once they all
     *  have it, it says so (and to save the show) */
    property int missingAtOpen: 0
    /** The types of «Brought by the show» not ticked, by their hash (those
     *  «Not now» was said of start unticked) */
    property var unticked: ({})

    /** The hashes of the rows of «Brought by the show» ticked */
    function tickedHashes() {
        return report.carried.filter(row => unticked[row.hash] !== true).map(row => row.hash)
    }
    function setTicked(hash, on) {
        let copy = Object.assign({}, unticked)
        copy[hash] = !on
        unticked = copy
    }
    /** What GDTF-Share is searched for: the maker and the model, without the
     *  « (GDTF)» an import adds */
    function searchText(row) {
        return (row.manufacturer + " " + row.model).replace(/ \(GDTF\)$/, "")
    }
    /** The first names of $names, and «…» when there are more */
    function namesText(names) {
        const shown = names.slice(0, 4).join(", ")
        return names.length > 4 ? shown + "…" : shown
    }
    /** Why a fixture has no definition: the library lacks its model, the
     *  mode, or its mode has another channel count */
    function reasonText(row) {
        if (row.reason === "mode")
            return qsTr("Your version of it has no mode “%1”").arg(row.mode)
        if (row.reason === "channels")
            return qsTr("Your version of the mode has %1 channels; the show, %2").arg(row.libraryChannels).arg(row.channels)
        return qsTr("It isn't in your library")
    }
    /** Where a type the show brought comes from */
    function originText(row) {
        switch (row.origin) {
        case "gdtf": return qsTr("GDTF")
        case "ofl": return qsTr("Open Fixture Library")
        case "builtin": return qsTr("Built-in library of another version")
        case "generic": return qsTr("Generic of another version")
        case "folder": return qsTr("A file beside the show")
        case "show": return qsTr("Brought by another show")
        default: return qsTr("Made by a user")
        }
    }
    /** Every fixture without its definition has one channel: they are
     *  dimmers meanwhile (nothing to say of «only dark») */
    readonly property bool anyDarkOnly: report.missing.some(row => row.channels > 1)
    /** «Use my library's» can move the fixtures of $row: each mode of it
     *  they use has the same number of channels there (all of them or none) */
    function canUseLibrary(row) {
        return row.modes.every(mode => mode.libraryChannels >= 0 && mode.libraryChannels === mode.showChannels)
    }
    /** How a mode of the show differs from the one of the library */
    function differenceText(mode) {
        if (mode.libraryChannels < 0)
            return qsTr("Mode %1: your library doesn't have it").arg(mode.mode)
        if (mode.showChannels !== mode.libraryChannels)
            return qsTr("Mode %1: %2 channels in the show, %3 in your library")
                   .arg(mode.mode).arg(mode.showChannels).arg(mode.libraryChannels)
        if (mode.channel < 0)
            return qsTr("Mode %1: its heads are different in your library").arg(mode.mode)
        if (mode.showChannel.length > 0 && mode.libraryChannel.length > 0 && mode.showChannel !== mode.libraryChannel)
            return qsTr("Mode %1: channel %2 is “%3” in the show and “%4” in your library")
                   .arg(mode.mode).arg(mode.channel + 1).arg(mode.showChannel).arg(mode.libraryChannel)
        return qsTr("Mode %1: channel %2 (“%3”) does something else in your library")
               .arg(mode.mode).arg(mode.channel + 1).arg(mode.showChannel)
    }

    function addTicked() {
        const hashes = tickedHashes()
        if (hashes.length === 0)
            return
        const result = report.addToLibrary(hashes)
        if (result.added > 0)
            message(qsTr("%n fixture type(s) added to your library", "", result.added), false)
        if (result.added < hashes.length)
            message(qsTr("%n fixture type(s) couldn't be written into your library", "", hashes.length - result.added), true)
    }
    function declineAll() {
        report.declineCarried(report.carried.filter(row => !row.declined).map(row => row.hash))
        let copy = {}
        for (const row of report.carried)
            copy[row.hash] = true
        unticked = copy
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(720, parent ? parent.width - 48 : 720)
    height: Math.min(implicitHeight, parent ? parent.height - 48 : 640)
    modal: true
    // (Esc closes it, before Stop all: a dialog of the setup. The window's
    // Esc is an application shortcut: the Keys of its content take it first)
    focus: true
    closePolicy: Popup.CloseOnEscape
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    onAboutToShow: {
        missingAtOpen = report.missingCount
        let copy = {}
        for (const row of report.carried)
            if (row.declined)
                copy[row.hash] = true
        unticked = copy
    }

    AppFileDialog {
        id: importDialog
        kind: "fixtures"
        title: qsTr("Import fixture definitions")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Fixture definitions (*.qxf *.gdtf *.zip)"), qsTr("All files (*)")]
        onAccepted: Core.library.importFiles(selectedFiles)
    }
    // (its fixtures searched with the model typed in)
    GdtfShareDialog { id: shareDialog }

    /** The title of a section: its glyph in its colour, and how many */
    component SectionTitle: RowLayout {
        property string glyph
        property color tint
        property alias text: titleText.text
        property string count: ""
        Layout.fillWidth: true
        spacing: 8
        IconLabel { icon: parent.glyph; size: 14; color: parent.tint }
        Text {
            id: titleText
            Layout.fillWidth: true
            color: Theme.text
            font.weight: Font.Bold
            wrapMode: Text.WordWrap
        }
        Text {
            visible: text.length > 0
            text: parent.count
            color: Theme.textFaint
            font.pixelSize: Theme.fontSmall
        }
    }

    contentItem: ColumnLayout {
        spacing: 12
        // Esc closes it: before the Esc of the window (Stop all) takes it,
        // also from a check box of it
        focus: true
        Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && !Core.stopFading
        Keys.onEscapePressed: dialog.close()

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            IconLabel {
                icon: dialog.report.missingCount > 0 ? Theme.iconWarning : Theme.iconLight
                size: 18
                color: dialog.report.missingCount > 0 ? Theme.readable(Theme.warning) : Theme.accent
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Fixtures of this show")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
                wrapMode: Text.WordWrap
            }
        }
        // (nothing to say: they are all those of the library)
        Text {
            Layout.fillWidth: true
            visible: dialog.report.count === 0 && dialog.missingAtOpen === 0
            wrapMode: Text.WordWrap
            text: qsTr("Every fixture type of this show is in your library, as the show has it.")
            color: Theme.textDim
        }

        AppScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: sections.implicitHeight
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                id: sections
                width: scroll.availableWidth
                spacing: 18

                // 1. the fixtures without their definition (stand-ins)
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: dialog.report.missing.length > 0 || dialog.missingAtOpen > 0
                    spacing: 8

                    SectionTitle {
                        glyph: Theme.iconWarning
                        tint: Theme.readable(Theme.warning)
                        text: qsTr("Missing their definition")
                        count: dialog.report.missingCount > 0 ? qsTr("%n fixture(s)", "", dialog.report.missingCount) : ""
                    }
                    // (only dark: those of several channels; one of a single
                    // channel is a dimmer as before)
                    Text {
                        Layout.fillWidth: true
                        visible: dialog.report.missing.length > 0 && dialog.anyDarkOnly
                        wrapMode: Text.WordWrap
                        text: qsTr("Until their definition comes they can only go dark: their scenes and cues still send their values, and the grand master, Blackout, the masters and Stop all take them down, but nothing lights them up (@, Identify, the mixer, FX). One of a single channel is still a dimmer. Saving keeps their model in the show.")
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                    }
                    Text {
                        Layout.fillWidth: true
                        visible: dialog.report.missing.length > 0 && !dialog.anyDarkOnly
                        wrapMode: Text.WordWrap
                        text: qsTr("They work as dimmers until their definition comes. Saving keeps their model in the show.")
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                    }
                    Repeater {
                        model: dialog.report.missing
                        delegate: Rectangle {
                            id: missingRow
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: missingLayout.implicitHeight + 16
                            radius: Theme.radiusSmall
                            color: Qt.alpha(Theme.warning, 0.08)
                            border.color: Qt.alpha(Theme.warning, 0.45)

                            RowLayout {
                                id: missingLayout
                                anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; leftMargin: 10; rightMargin: 8 }
                                spacing: 10
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        Layout.fillWidth: true
                                        text: missingRow.modelData.manufacturer + " · " + missingRow.modelData.model
                                              + " · " + qsTr("mode %1").arg(missingRow.modelData.mode)
                                        color: Theme.text
                                        font.weight: Font.DemiBold
                                        wrapMode: Text.WordWrap
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("%n fixture(s)", "", missingRow.modelData.fixtures) + " · "
                                              + qsTr("%n channel(s)", "", missingRow.modelData.channels) + ": "
                                              + dialog.namesText(missingRow.modelData.names)
                                        color: Theme.textDim
                                        font.pixelSize: Theme.fontSmall
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: dialog.reasonText(missingRow.modelData)
                                        color: Theme.readable(Theme.warning)
                                        font.pixelSize: Theme.fontSmall
                                        wrapMode: Text.WordWrap
                                    }
                                }
                                AppButton {
                                    text: qsTr("Search GDTF-Share…")
                                    iconGlyph: Theme.iconSearch
                                    ToolTip.text: qsTr("Search “%1” on GDTF-Share, with your free account").arg(dialog.searchText(missingRow.modelData))
                                    ToolTip.visible: hovered
                                    ToolTip.delay: 500
                                    onClicked: shareDialog.openSearch(dialog.searchText(missingRow.modelData))
                                }
                            }
                        }
                    }
                    // all of them have it now
                    Text {
                        Layout.fillWidth: true
                        visible: dialog.report.missing.length === 0 && dialog.missingAtOpen > 0
                        wrapMode: Text.WordWrap
                        text: qsTr("The %n fixture(s) have their definition now. Save the show to keep it so.", "", dialog.missingAtOpen)
                        color: Theme.readable(Theme.success)
                    }
                    AppButton {
                        visible: dialog.report.missing.length > 0
                        text: qsTr("Import fixture files…")
                        iconGlyph: Theme.iconImport
                        ToolTip.text: qsTr(".qxf definitions (QLC+ format), .gdtf files, or a .zip with them")
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        onClicked: importDialog.start()
                    }
                }

                // 2. the types the show brought that the library lacks
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: dialog.report.carried.length > 0
                    spacing: 8

                    SectionTitle {
                        glyph: Theme.iconLight
                        tint: Theme.accent
                        text: qsTr("Brought by the show")
                        count: qsTr("%n type(s)", "", dialog.report.carried.length)
                    }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: qsTr("These types aren't in your library: the show brings their definition and uses it. Added to your library, other shows can use them too.")
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                    }
                    Repeater {
                        model: dialog.report.carried
                        delegate: RowLayout {
                            id: carriedRow
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 8
                            CheckBox {
                                checked: dialog.unticked[carriedRow.modelData.hash] !== true
                                onToggled: dialog.setTicked(carriedRow.modelData.hash, checked)
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Text {
                                    Layout.fillWidth: true
                                    text: carriedRow.modelData.manufacturer + " · " + carriedRow.modelData.model
                                    color: Theme.text
                                    font.weight: Font.DemiBold
                                    wrapMode: Text.WordWrap
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: [dialog.originText(carriedRow.modelData),
                                           qsTr("%n fixture(s)", "", carriedRow.modelData.fixtures),
                                           carriedRow.modelData.declined ? qsTr("you said “Not now”") : ""]
                                          .filter(t => t.length > 0).join(" · ")
                                    color: Theme.textDim
                                    font.pixelSize: Theme.fontSmall
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Item { Layout.fillWidth: true }
                        // (said once: the check of the setup doesn't offer them again)
                        AppButton {
                            visible: dialog.report.carried.some(row => !row.declined)
                            text: qsTr("Not now")
                            ToolTip.text: qsTr("They stay with this show only. This computer remembers it")
                            ToolTip.visible: hovered
                            ToolTip.delay: 500
                            onClicked: dialog.declineAll()
                        }
                        AppButton {
                            text: qsTr("Add to my library")
                            iconGlyph: Theme.iconPlus
                            primary: true
                            enabled: dialog.tickedHashes().length > 0
                            onClicked: dialog.addTicked()
                        }
                    }
                }

                // 3. the types whose version in the library has other channels
                ColumnLayout {
                    Layout.fillWidth: true
                    visible: dialog.report.conflicts.length > 0
                    spacing: 8

                    SectionTitle {
                        glyph: Theme.iconWarning
                        tint: Theme.readable(Theme.warning)
                        text: qsTr("Different from your library")
                        count: qsTr("%n type(s)", "", dialog.report.conflicts.length)
                    }
                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: qsTr("Your library has another version of them with other channels: this show uses its own, the one it was programmed with.")
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                    }
                    Repeater {
                        model: dialog.report.conflicts
                        delegate: Rectangle {
                            id: conflictRow
                            required property var modelData
                            Layout.fillWidth: true
                            implicitHeight: conflictLayout.implicitHeight + 16
                            radius: Theme.radiusSmall
                            color: Qt.alpha(Theme.warning, 0.08)
                            border.color: Qt.alpha(Theme.warning, 0.45)

                            RowLayout {
                                id: conflictLayout
                                anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; leftMargin: 10; rightMargin: 8 }
                                spacing: 10
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Text {
                                        Layout.fillWidth: true
                                        text: conflictRow.modelData.manufacturer + " · " + conflictRow.modelData.model
                                        color: Theme.text
                                        font.weight: Font.DemiBold
                                        wrapMode: Text.WordWrap
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("%n fixture(s)", "", conflictRow.modelData.fixtures)
                                        color: Theme.textDim
                                        font.pixelSize: Theme.fontSmall
                                    }
                                    Repeater {
                                        model: conflictRow.modelData.modes
                                        delegate: Text {
                                            required property var modelData
                                            Layout.fillWidth: true
                                            text: dialog.differenceText(modelData)
                                            color: Theme.readable(Theme.warning)
                                            font.pixelSize: Theme.fontSmall
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                    // (another number of channels: the show can
                                    // carry one version of a model, so none move)
                                    Text {
                                        Layout.fillWidth: true
                                        visible: !dialog.canUseLibrary(conflictRow.modelData)
                                        text: qsTr("Your library's can't be used while a mode has another number of channels there: patch those fixtures again first (Patch › Edit)")
                                        color: Theme.textDim
                                        font.pixelSize: Theme.fontSmall
                                        wrapMode: Text.WordWrap
                                    }
                                }
                                AppButton {
                                    text: qsTr("Use my library's")
                                    iconGlyph: Theme.iconRefresh
                                    enabled: dialog.canUseLibrary(conflictRow.modelData)
                                    onClicked: useLibraryConfirm.ask(conflictRow.modelData)
                                }
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("Close"); onClicked: dialog.close() }
        }
    }

    // «Use my library's»: what it does, before it does it
    Popup {
        id: useLibraryConfirm
        property var row: null
        function ask(conflict) {
            row = conflict
            open()
        }

        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(480, parent ? parent.width - 64 : 480)
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape
        padding: 18
        background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

        contentItem: ColumnLayout {
            spacing: 12
            // Esc closes only this question, before the Esc of the window
            focus: true
            Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && !Core.stopFading
            Keys.onEscapePressed: useLibraryConfirm.close()
            Text {
                Layout.fillWidth: true
                text: qsTr("Use the version of your library?")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: useLibraryConfirm.row
                      ? qsTr("The %n fixture(s) of %1 move to the version of your library. Their scenes, cues and palettes stay on the same channel numbers: check that they do the same.",
                             "", useLibraryConfirm.row.fixtures).arg(useLibraryConfirm.row.model)
                      : ""
                color: Theme.textDim
            }
            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                AppButton { text: qsTr("Cancel"); onClicked: useLibraryConfirm.close() }
                AppButton {
                    text: qsTr("Use my library's")
                    primary: true
                    accentColor: Theme.warning
                    onClicked: {
                        const row = useLibraryConfirm.row
                        useLibraryConfirm.close()
                        const result = dialog.report.useLibrary(row.manufacturer, row.model)
                        if (result.moved === undefined)
                            dialog.message(qsTr("The version of your library can't be read: the show keeps its own"), true)
                        // (all of them or none: nothing moved)
                        else if (result.refused && result.libraryChannels < 0)
                            dialog.message(qsTr("Nothing changed: your library has no mode “%1”. Patch those fixtures again first (Patch › Edit)")
                                           .arg(result.mode), true)
                        else if (result.refused)
                            dialog.message(qsTr("Nothing changed: mode %1 has %2 channels in your library and %3 in the show. Patch those fixtures again first (Patch › Edit)")
                                           .arg(result.mode).arg(result.libraryChannels).arg(result.showChannels), true)
                        else
                            dialog.message(qsTr("%n fixture(s) use the version of your library now", "", result.moved), false)
                    }
                }
            }
        }
    }
}
